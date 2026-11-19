// qwiic_tmf882x.cpp
//
// This is a library written for SparkFun Qwiic TMF882X boards
//
// SparkFun sells these boards at its website: www.sparkfun.com
//
// Do you like this library? Help support SparkFun. Buy a board!
//
//  SparkFun Qwiic dToF Imager - TMF8820        https://www.sparkfun.com/products/19036
//  SparkFun Qwiic Mini dToF Imager - TMF8820   https://www.sparkfun.com/products/19218
//  SparkFun Qwiic Mini dToF Imager - TMF8821   https://www.sparkfun.com/products/19451
//  SparkFun Qwiic dToF Imager - TMF8821        https://www.sparkfun.com/products/19037
//
// Written by Kirk Benell @ SparkFun Electronics, April 2022
//
// This library provides an abstract interface to the underlying TMF882X
// SDK that is provided by AMS.
//
// Repository:
//     https://github.com/sparkfun/SparkFun_Qwiic_TMF882X_Arduino_Library
//
//
// SparkFun code, firmware, and software is released under the MIT
// License(http://opensource.org/licenses/MIT).
//
// SPDX-License-Identifier: MIT
//
//    The MIT License (MIT)
//
//    Copyright (c) 2022 SparkFun Electronics
//    Permission is hereby granted, free of charge, to any person obtaining a
//    copy of this software and associated documentation files (the "Software"),
//    to deal in the Software without restriction, including without limitation
//    the rights to use, copy, modify, merge, publish, distribute, sublicense,
//    and/or sell copies of the Software, and to permit persons to whom the
//    Software is furnished to do so, subject to the following conditions: The
//    above copyright notice and this permission notice shall be included in all
//    copies or substantial portions of the Software. THE SOFTWARE IS PROVIDED
//    "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT
//    NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR
//    PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
//    HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
//    ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
//    CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

/*
 *
 * Original source:
 * https://github.com/sparkfun/SparkFun_Qwiic_TMF882X_Arduino_Library/blob/main/src/qwiic_tmf882x.cpp
 *
 * Modifications:
 * - Rewritten from a C++ class (QwDevTMF882X) to plain C functions operating
 *   on a tmf882x_dev_t struct pointer.
 * - Class member fields (_TOF, _isInitialized, _i2cAddress, _i2cBus, _debug)
 *   replaced by struct fields (tof, initialized, addr, i2c_bus, debug).
 * - Callback setters (setMeasurementHandler etc.) removed; callbacks are now
 *   assigned directly to the corresponding function-pointer fields in
 *   tmf882x_dev_t.
 * - sdkMessageHandler() renamed to tmf882x_sdk_msg_handler().
 * - writeRegisterRegion / readRegisterRegion moved to free functions using
 *   Zephyr i2c_write() / i2c_write_read() directly.
 * - Added measurement_loop(), tmf882x_start_measuring_single(), and
 *   tmf882x_stop_measuring().
 * - Removed setCommunicationBus() and sfe_set_output_device() calls.
 */


#include "qwiic_tmf882x_zephyr.h"
#include "tmf882x_interface.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/i2c.h>
#include <string.h>
#include "tof_bin_image.h"
#include "sfe_zephyr.h"

bool initializeTMF882x(tmf882x_dev_t *dev)
{
    // init the underlying SDK: pass tof handle and dev as the private context
    tmf882x_init(&dev->tof, dev);

    if (dev->debug)
        tmf882x_dev_set_debug(dev, true);

    if (tmf882x_open(&dev->tof)) {
        tof_err((void *)dev, "ERROR - Unable to open the TMF882X");
        return false;
    }

    // Load the firmware image that is part of the TMF882X SDK. Without
    // firware, the device won't work
    if (!tmf882x_load_firmware(dev, tof_bin_image, tof_bin_image_length)) {
        // Fallback:
        //    Firmware upload failed. See if the device can move to app
        //    mode using the onboard image.
        if (tmf882x_mode_switch(&dev->tof, TMF882X_MODE_APP))
            return false;
    }

    // Make sure we are running application mode
    if (tmf882x_get_mode(&dev->tof) != TMF882X_MODE_APP) {
        tof_err((void *)dev, "ERROR - The TMF882X failed to enter APP mode.");
        return false;
    }

    return true;
}

bool tmf882x_load_firmware(tmf882x_dev_t *dev, const unsigned char *firmware_bin, unsigned long length)
{

    if (!firmware_bin || !length)
        return false;

    // Do a mode switch to the bootloader (bootloader mode necessary for FWDL)
    if (tmf882x_mode_switch(&dev->tof, TMF882X_MODE_BOOTLOADER))
    {
        tof_err((void *)dev, "ERROR - Switch to TMF882X Switch to Bootloader failed");
        return false;
    }

    // Load the firmware.
    if (tmf882x_fwdl(&dev->tof, FWDL_TYPE_BIN, firmware_bin, length))
    {
        tof_err((void *)dev, "ERROR - Upload of firmware image failed");
        return false;
    }

    return true;
}

bool tmf882x_is_connected(tmf882x_dev_t *dev)
{
    int err = 0;
    uint8_t dummy;
    err = i2c_read(dev->i2c_bus, &dummy, 1, dev->addr);
    if (err) {
        printk("Sensor not connected\n");
        return false;
    }
    return true;
}

bool tmf882x_set_i2c_address(tmf882x_dev_t *dev, uint8_t address)
{
    // Initialized? Is the address legal?
    if (!dev->initialized || address < 0x08 || address > 0x77)
        return false;

    if (address == dev->addr)
        return true;

    struct tmf882x_mode_app_config tofConfig;

    // Get the config struct from the underlying SDK
    if (tmf882x_ioctl(&dev->tof, IOCAPP_GET_CFG, NULL, &tofConfig))
        return false;

    // change the address in the config
    tofConfig.i2c_slave_addr = address;

    if (tmf882x_ioctl(&dev->tof, IOCAPP_SET_CFG, &tofConfig, NULL))
        return false;

    // Switch to the address in the config page
    uint8_t cmdCode = TMF8X2X_COM_CMD_STAT__cmd_stat__CMD_I2C_SLAVE_ADDRESS;
    if (tmf882x_write_register_region(dev, TMF8X2X_COM_CMD_STAT, &cmdCode, sizeof(uint8_t)))
        return false;

    // If we are here, the address should've been changed
    dev->addr = address;

    return true;
}

uint8_t tmf882x_get_i2c_address(tmf882x_dev_t *dev)
{
    return dev->addr;
}

bool tmf882x_get_application_version(tmf882x_dev_t *dev, char *p_version, uint8_t vlen)
{
    if (!dev->initialized)
        return false;

    // verify we are in app mode
    if (tmf882x_get_mode(&dev->tof) != TMF882X_MODE_APP) // failed to open into application mode....
        return false;

    if (!tmf882x_get_firmware_ver(&dev->tof, p_version, vlen))
        return false;

    return true;
}

bool tmf882x_get_device_uid(tmf882x_dev_t *dev, struct tmf882x_mode_app_dev_UID *uid){

    if (!dev->initialized)
        return false;

    // Get the UID from the device
    if (tmf882x_ioctl(&dev->tof, IOCAPP_DEV_UID, NULL, uid))
        return false;

    return true;
}   

bool tmf882x_set_calibration(tmf882x_dev_t *dev, struct tmf882x_mode_app_calib *tof_calib)
{
    if (!dev->initialized)
        return false;

    if (!tof_calib->calib_len)
        return false;

    if (tmf882x_ioctl(&dev->tof, IOCAPP_SET_CALIB, tof_calib, NULL))
        return false;

    return true;
}

bool tmf882x_get_calibration(tmf882x_dev_t *dev, struct tmf882x_mode_app_calib *tof_calib)
{
    if (!dev->initialized)
        return false;

    if (tmf882x_ioctl(&dev->tof, IOCAPP_GET_CALIB, NULL, tof_calib))
        return false;

    return true;
}

bool tmf882x_factory_calibration(tmf882x_dev_t *dev, struct tmf882x_mode_app_calib *tof_calib)
{
    if (!dev->initialized)
        return false;

    if (tmf882x_ioctl(&dev->tof, IOCAPP_DO_FACCAL, NULL, tof_calib))
        return false;

    return true;
}

bool tmf882x_get_config(tmf882x_dev_t *dev, struct tmf882x_mode_app_config *tof_config)
{
    if (!dev->initialized)
        return false;

    if (tmf882x_ioctl(&dev->tof, IOCAPP_GET_CFG, NULL, tof_config))
        return false;

    return true;
}

bool tmf882x_set_config(tmf882x_dev_t *dev, struct tmf882x_mode_app_config *tof_config)
{
    if (!dev->initialized)
        return false;

    if (tmf882x_ioctl(&dev->tof, IOCAPP_SET_CFG, tof_config, NULL))
        return false;

    return true;
}

uint8_t tmf882x_get_current_spad_map(tmf882x_dev_t *dev)
{
    if (!dev->initialized)
        return 0;

    struct tmf882x_mode_app_config tofConfig;

    if (!tmf882x_get_config(dev, &tofConfig))
        return 0;

    return tofConfig.spad_map_id;
}

bool tmf882x_set_current_spad_map(tmf882x_dev_t *dev, uint8_t id_spad)
{
    if (!dev->initialized)
        return false;

    struct tmf882x_mode_app_config tofConfig;

    if (!tmf882x_get_config(dev, &tofConfig))
        return false;

    tofConfig.spad_map_id = id_spad;

    return tmf882x_set_config(dev, &tofConfig);
}

bool tmf882x_get_spad_config(tmf882x_dev_t *dev, struct tmf882x_mode_app_spad_config *tof_spad)
{
    if (!dev->initialized)
        return false;

    if (tmf882x_ioctl(&dev->tof, IOCAPP_GET_SPADCFG, NULL, tof_spad))
        return false;

    return true;
}

bool tmf882x_set_spad_config(tmf882x_dev_t *dev, struct tmf882x_mode_app_spad_config *tof_spad)
{
    if (!dev->initialized)
        return false;

    if (tmf882x_ioctl(&dev->tof, IOCAPP_SET_SPADCFG, tof_spad, NULL))
        return false;

    return true;
}

void tmf882x_set_sample_delay(tmf882x_dev_t *dev, uint16_t delay_ms)
{
    if (dev && delay_ms > 0)
        dev->sample_delay_ms = delay_ms;
}

uint16_t tmf882x_get_sample_delay(tmf882x_dev_t *dev)
{
    return dev ? dev->sample_delay_ms : 0;
}

void tmf882x_dev_set_debug(tmf882x_dev_t *dev, bool enable)
{
    if (!dev)
        return;
    dev->debug = enable;
    if (dev->initialized)
        tmf882x_set_debug(&dev->tof, enable);
}

void tmf882x_set_message_level(tmf882x_dev_t *dev, uint8_t msg)
{
    if (dev)
        dev->output_settings = msg;
}

uint8_t tmf882x_get_message_level(tmf882x_dev_t *dev)
{
    return dev ? dev->output_settings : 0;
}

/* Internal measurement loop - not exposed in the public header */
static int measurement_loop(tmf882x_dev_t *dev, uint32_t req_measurements, uint32_t timeout_ms)
{
    if (!dev->initialized)
        return -1;

    dev->stop_measuring = false;
    dev->last_measurement = NULL;
    dev->n_measurements = 0;

    /* need at least a limit, timeout, or a callback to avoid an infinite loop */
    if (req_measurements == 0 &&
        !(dev->on_measurement || dev->on_histogram || dev->on_message || timeout_ms))
        return -1;

    if (tmf882x_start(&dev->tof))
        return -1;

    int64_t start_time = 0;
    if(timeout_ms){
        start_time = sfe_millis();
    }

    // data collection/process pump for SDK
    do {
        if (tmf882x_process_irq(&dev->tof)) // something went wrong
            break;

        if (dev->stop_measuring) // caller set the stop flag
            break;

        if (req_measurements && dev->n_measurements == (uint16_t)req_measurements) // reached our limit/goal
            break;

        if (timeout_ms && (sfe_millis() - start_time) >= timeout_ms)
            break;

        sfe_msleep(dev->sample_delay_ms);

    } while (true);

    tmf882x_stop(&dev->tof);

    return (int)dev->n_measurements;
}

int tmf882x_start_measuring(tmf882x_dev_t *dev, uint32_t req_measurements, uint32_t timeout_ms)
{
    if (!dev->initialized)
        return -1;

    return measurement_loop(dev, req_measurements, timeout_ms);
}

int tmf882x_start_measuring_single(tmf882x_dev_t *dev,
                                    struct tmf882x_msg_meas_results *results,
                                    uint32_t timeout_ms)
{
    if (!dev->initialized)
        return -1;

    if (measurement_loop(dev, 1, timeout_ms) < 0)
        return -1;

    if (!dev->last_measurement) {
        if (results)
            memset(results, 0, sizeof(struct tmf882x_msg_meas_results));
        return -1;
    }

    if (results)
        memcpy(results, dev->last_measurement, sizeof(struct tmf882x_msg_meas_results));

    return 1;
}

void tmf882x_stop_measuring(tmf882x_dev_t *dev)
{
    if (dev)
        dev->stop_measuring = true;
}

int32_t tmf882x_sdk_msg_handler(tmf882x_dev_t *dev, struct tmf882x_msg *msg)
{
    if (!msg || !dev->initialized)
        return -1;

    /* general message handler takes priority */
    if (dev->on_message) {
        dev->on_message(msg);
        return 0;
    }

    switch (msg->hdr.msg_id) {

    case ID_MEAS_RESULTS:
        dev->n_measurements++;
        dev->last_measurement = &msg->meas_result_msg;
        if (dev->on_measurement)
            dev->on_measurement(dev->last_measurement);
        break;

    case ID_HISTOGRAM:
        if (dev->on_histogram)
            dev->on_histogram(&msg->hist_msg);
        break;

    case ID_MEAS_STATS:
        if (dev->on_stats)
            dev->on_stats(&msg->meas_stat_msg);
        break;

    case ID_ERROR:
        if (dev->on_error)
            dev->on_error(&msg->err_msg);
        break;

    default:
        break;
    }

    return 0;
}

int32_t tmf882x_write_register_region(tmf882x_dev_t *dev, uint8_t reg,
                                       uint8_t *data, uint16_t length)
{
    /* prepend register address then send the whole buffer in one i2c_write */
    uint8_t tx[length + 1];
    tx[0] = reg;
    memcpy(&tx[1], data, length);
    return i2c_write(dev->i2c_bus, tx, (uint32_t)(length + 1), dev->addr);
}

int32_t tmf882x_read_register_region(tmf882x_dev_t *dev, uint8_t reg,
                                      uint8_t *data, uint16_t length)
{
    return i2c_write_read(dev->i2c_bus, dev->addr, &reg, 1, data, length);
}
