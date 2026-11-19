/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include <stdlib.h>
#include <zephyr/settings/settings.h>
#include "TMF882x/qwiic_tmf882x_zephyr.h"
#include "TMF882x/inc/tmf8x2x_config_page_common.h"
#include "TMF882x/qwiic_tmf882x_zephyr.h"
#include "wireless_uart.h"
#include "serial.h"


#define TMF8820_ADDR  0x41

#define SENSITIVITY 100 // [milimiters]
#define ERROR_COMPENSATION 1.05 // Obtained from testing 

#define START_MEASURING 1
#define STOP_MEASURING 2 

extern tmf882x_dev_t tmf882x;

/**
 * @brief Initialize the TMF882x sensor, configure operational parameters,
 *        load or perform factory calibration, and continuously poll for
 *        distance measurements, waiting for a BLE connection before starting
 *
 * @return 0 on success, -1 on configuration error
 */
int tmf882x_thread();

/**
 * @brief Callback invoked on each measurement frame; selects the result with
 *        the highest confidence and sends the distance over BLE if it changed
 *        by more than SENSITIVITY mm since the last reported value
 *
 * @param[in] result_frames   pointer to the measurement results structure
 *                            containing all sub-captures for this frame
 */
void measurement_frames(struct tmf882x_msg_meas_results *result_frames);

/**
 * @brief Parse a received BLE ASCII command buffer and return the
 *        corresponding command code (START_MEASURING or STOP_MEASURING)
 *
 * @param[in] rxDataIdx   number of valid bytes in the receive buffer
 * @param[in] rxData      pointer to the receive buffer containing the
 *                        ASCII command string (case-insensitive)
 *
 * @return START_MEASURING or STOP_MEASURING on success, -EINVAL if the
 *         command is not recognized
 */
int parse_wu_ascii_cmd(uint8_t rxDataIdx, uint8_t *rxData);

/**
 * @brief Parse an incoming BLE command, execute the corresponding action
 *        (start or stop measuring), and enqueue a status response string
 *        for transmission back to the central device
 *
 * @param[in] cmd_length   number of valid bytes in the receive buffer
 * @param[in] rxData       pointer to the receive buffer containing the
 *                         ASCII command string
 */
void process_rx_data(uint8_t cmd_length, uint8_t *rxData);

/**
 * @brief Verify the I2C device is ready and apply the fast-mode controller
 *        configuration to the I2C bus
 *
 * @return 0 on success, -1 if the device is not ready or configuration fails
 */
int i2c_bus_config(void);

/**
 * @brief Configure the TMF882x device structure with default parameters,
 *        attach the I2C bus, register the measurement callback, and call
 *        the driver initialization routine
 *
 * @param[in,out] dev   pointer to the TMF882x device structure to initialize
 */
void tmf882x_sensor_init_config(tmf882x_dev_t *dev);

/**
 * @brief Settings subsystem handler that restores factory calibration data
 *        from persistent storage into the module-level factoryCal structure
 *
 * @param[in] name      settings key name relative to the handler root
 * @param[in] len       length in bytes of the stored value
 * @param[in] read_cb   callback used to read the stored bytes
 * @param[in] cb_arg    opaque argument passed to read_cb
 *
 * @return 0 on success, -EINVAL if the stored size exceeds the buffer,
 *         -ENOENT if the key is not handled, or a negative error code from
 *         read_cb on read failure
 */
int calib_settings_set(const char *name, size_t len,
                               settings_read_cb read_cb, void *cb_arg);

/**
 * @brief Run the TMF882x factory calibration routine using a high-accuracy
 *        configuration (4M kilo-iterations) and store the result in the
 *        module-level factoryCal structure
 *
 * @param[in,out] dev   pointer to an initialized TMF882x device structure
 *
 * @return 0 on success, -1 if reading/writing the device configuration or
 *         the factory calibration procedure fails
 */
int tmf882x_calibration(tmf882x_dev_t *dev);
