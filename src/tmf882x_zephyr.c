/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "tmf882x_zephyr.h"

#if DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(i2c_0))
#define I2C_DEV_NODE DT_ALIAS(i2c_0)
#else
#error "Please set the correct I2C device"
#endif

LOG_MODULE_DECLARE(tmf882x_log, CONFIG_TMF882X_LOG_LEVEL);

const struct device *const i2c_dev = DEVICE_DT_GET(I2C_DEV_NODE);

uint32_t i2c_cfg = I2C_SPEED_SET(I2C_SPEED_FAST) | I2C_MODE_CONTROLLER;

tmf882x_dev_t tmf882x;
uint32_t previous_best = 0;

static struct tmf882x_mode_app_calib factoryCal;

int i2c_bus_config(void)
{
    if (!device_is_ready(i2c_dev)) {
        printk("i2c device is not ready\n");
        return -1;
    }

    if (i2c_configure(i2c_dev, i2c_cfg)) {
        printk("I2C config failed\n");
        return -1;
    }

    printk("i2c bus ready\n");
    return 0;
}

void tmf882x_sensor_init_config(tmf882x_dev_t *dev)
{
    i2c_bus_config();

    dev->addr             = TMF8820_ADDR;
    dev->i2c_bus          = i2c_dev;
    if (!device_is_ready(dev->i2c_bus)) {
        printk("I2C bus not ready, skipping TMF882x init\n");
        return;
    } else {
        dev->initialized      = false;
        dev->output_settings  = TMF882X_MSG_NONE;
        dev->sample_delay_ms  = kDefaultSampleDelayMS;
        dev->debug            = true;
        dev->on_measurement   = measurement_frames;

        if (!tmf882x_is_connected(dev)) {
            printk("TMF882x not found on I2C bus\n");
            return;
        }

        if (initializeTMF882x(dev) == true) {
            dev->initialized = true;
        } else {
            printk("TMF882x init error\n");
        }
    }
}

int calib_settings_set(const char *name, size_t len,
                               settings_read_cb read_cb, void *cb_arg)
{
    const char *next;
    int rc;

    if (settings_name_steq(name, "calibrationData", &next) && !next) {
        if (len > sizeof(factoryCal)) {
            return -EINVAL;
        }

        rc = read_cb(cb_arg, &factoryCal, len);
        if (rc >= 0) {
            return 0;
        }

        return rc;
    } else if (settings_name_steq(name, "calibLen", &next) && !next) {
        if (len > sizeof(factoryCal.calib_len)) {
            return -EINVAL;
        }

        rc = read_cb(cb_arg, &factoryCal.calib_len, len);
        if (rc >= 0) {
            return 0;
        }

        return rc;
    }

    return -ENOENT;
}


struct settings_handler nvs_settings_calib = {
    .name  = "calib",
    .h_set = calib_settings_set
};


int tmf882x_calibration(tmf882x_dev_t *dev)
{
    struct tmf882x_mode_app_config tofConfig;

    if (!tmf882x_get_config(dev, &tofConfig)) {
        printk("Error - unable to get device configuration.\n");
        return -1;
    }

    tofConfig.report_period_ms = 500;
    tofConfig.kilo_iterations  = 4000; // 4M iterations for accuracy, see datasheet section 7.3
    tofConfig.power_cfg        = TMF8X2X_COM_POWER_CFG__keep_pll_running;

    if (!tmf882x_set_config(dev, &tofConfig)) {
        printk("Error - unable to set device configuration.\n");
        return -1;
    }

    if (!tmf882x_factory_calibration(dev, &factoryCal)) {
        printk("Error - Factory Calibration Failed.\n");
        return -1;
    }

    return 0;
}


void measurement_frames(struct tmf882x_msg_meas_results *result_frames)
{
    uint8_t best_frame = 0;
    LOG_DBG("\n----- New measurement -----\n");
    if (!result_frames || result_frames->num_results == 0) {
        printk("No results in this frame\n");
        return;
    }

    for (int i = 0; i < (int)result_frames->num_results; i++) {
          LOG_INF("distance %u mm  (confidence %u)\n",
           result_frames->results[i].distance_mm,
           result_frames->results[i].confidence);

        if (result_frames->results[i].confidence > result_frames->results[best_frame].confidence)
            best_frame = i;
    }

    uint32_t current_best_mm = result_frames->results[best_frame].distance_mm;

    /* Only send if measurement changed by more than 100 mm from the last reported value */
    if (abs((int)current_best_mm - (int)previous_best) > SENSITIVITY)
    {
        previous_best = current_best_mm;

        current_best_mm = current_best_mm * ERROR_COMPENSATION;
        int len = snprintf(tx_buf, MSG_SIZE, "Distance: %d mm\n", current_best_mm);

        if (len > 0 && len < MSG_SIZE) 
        {
            k_msgq_put(&uart_msgq, tx_buf, K_NO_WAIT);
        }
    }
    
}

int tmf882x_thread() 
{
    struct tmf882x_mode_app_config tofConfig;

    tmf882x_sensor_init_config(&tmf882x);

    settings_subsys_init();
    settings_register(&nvs_settings_calib);
    settings_load();

    if (factoryCal.calib_len > 0) {
		// Save calibration results
        tmf882x_set_calibration(&tmf882x, &factoryCal);
        printk("Loaded calibration from NVS (%u bytes)\n", factoryCal.calib_len);
        tmf882x_get_calibration(&tmf882x, &factoryCal);
    } else {
        if (tmf882x_calibration(&tmf882x) == 0) {
            settings_save_one("calib/calibrationData", &factoryCal, factoryCal.calib_len);
            settings_save_one("calib/calibLen",        &factoryCal.calib_len, sizeof(factoryCal.calib_len));
            tmf882x_get_calibration(&tmf882x, &factoryCal);
            printk("Factory calibration done and saved (%u bytes)\n",
                   factoryCal.calib_len);
        } else {
            printk("Warning: running without calibration\n");
        }
    }

    // set operational config - must happen after sensor init
    if (!tmf882x_get_config(&tmf882x, &tofConfig)) {
        printk("Error - unable to get device configuration.\n");
        return -1;
    }


    // sensor sdk polling delay matches device report period to catch every measurement 
    tofConfig.report_period_ms = 33; 
    tmf882x.sample_delay_ms    = 33;
    tofConfig.kilo_iterations  = 500;
    tofConfig.spad_map_id      = 1;
    tofConfig.confidence_threshold = 20;
    tofConfig.power_cfg        = TMF8X2X_COM_POWER_CFG__goto_standby_timed |
                                 TMF8X2X_COM_POWER_CFG__low_power_osc_on;


    if (!tmf882x_set_config(&tmf882x, &tofConfig)) {
        printk("Error - unable to set device configuration.\n");
        return -1;
    }
    
    printk("TMF882x ready, waiting for BLE connection...\n");

    k_sem_take(&ble_connected_sem, K_FOREVER);  
    

    while (1)
    {
        if(tmf882x.stop_measuring) 
        {
            k_sem_take(&ble_connected_sem, K_FOREVER);
        } 

        tmf882x_start_measuring(&tmf882x, 1, 0);
        k_sleep(K_SECONDS(1));
    }


    return 0;
    
}


void process_rx_data(uint8_t cmd_length, uint8_t *rxData)
{
    int parsed_cmd = 0; 
    int len = 0;
    parsed_cmd = parse_wu_ascii_cmd(cmd_length, rxData);
    if(parsed_cmd  < 0)
    {
        len = snprintf(tx_buf, MSG_SIZE, "Valid commands: start / stop\n");

    } else 
    {
        switch (parsed_cmd)
        {
            case START_MEASURING:
                len = snprintf(tx_buf, MSG_SIZE, "Measuring...\n"); 
                if(tmf882x.stop_measuring == true){
                    /* Start after stop*/
                    k_sem_give(&ble_connected_sem);                      
                }
            break;

            case STOP_MEASURING:
                tmf882x_stop_measuring(&tmf882x);
                len = snprintf(tx_buf, MSG_SIZE, "Stopping measurements ...\n");
            break;

        default:
            len = snprintf(tx_buf, MSG_SIZE, "Invalid command\n");
            break;
        }

    }

    if (len > 0 && len < 32) 
    {
        k_msgq_put(&uart_msgq, tx_buf, K_NO_WAIT);
    }

}


int parse_wu_ascii_cmd(uint8_t rxDataIdx, uint8_t *rxData)
{
    /* Parse for case-insensitive "start" (5 chars) */
    if (rxDataIdx >= 5 &&
        (rxData[0] == 'S' || rxData[0] == 's') &&
        (rxData[1] == 'T' || rxData[1] == 't') &&
        (rxData[2] == 'A' || rxData[2] == 'a') &&
        (rxData[3] == 'R' || rxData[3] == 'r') &&
        (rxData[4] == 'T' || rxData[4] == 't'))
    {
        return START_MEASURING;
    }

    /* Parse for case-insensitive "stop" (4 chars) */
    if (rxDataIdx >= 4 &&
        (rxData[0] == 'S' || rxData[0] == 's') &&
        (rxData[1] == 'T' || rxData[1] == 't') &&
        (rxData[2] == 'O' || rxData[2] == 'o') &&
        (rxData[3] == 'P' || rxData[3] == 'p'))
    {
        return STOP_MEASURING;
    }

    return -EINVAL;
}
