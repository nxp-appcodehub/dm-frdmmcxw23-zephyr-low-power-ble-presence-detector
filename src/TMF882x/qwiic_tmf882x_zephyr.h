// qwiic_tmf882x.h
//
// This is a library written for SparkFun Qwiic TMF882X boards
//
// SparkFun sells these bpards at its website: www.sparkfun.com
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
//    https://github.com/sparkfun/SparkFun_Qwiic_TMF882X_Arduino_Library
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
 * Original source:
 * https://github.com/sparkfun/SparkFun_Qwiic_TMF882X_Arduino_Library/blob/main/src/qwiic_tmf882x.h
 *
 * Modifications:
 * - QwDevTMF882X C++ class replaced by the tmf882x_dev_t C struct.
 * - All class member functions replaced by free C function declarations.
 * - Arduino-specific types (QwI2C, Stream) removed; Zephyr
 *   const struct device *i2c_bus added to the struct.
 * - Callback setters removed; callbacks are assigned directly as
 *   function-pointer fields in tmf882x_dev_t.
 * - Added declarations for tmf882x_sdk_msg_handler,
 *   tmf882x_write_register_region, and tmf882x_read_register_region.
 * - Added tmf882x_start_measuring_single() and tmf882x_stop_measuring().
 */


#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <zephyr/drivers/i2c.h>

/* AMS SDK headers */
#include "inc/tmf882x.h"
#include "tmf882x_interface.h"

/* Default I2C address for the TMF882X sensor */
#define kDefaultTMF882XAddress  0x41

/* Default delay (ms) used between samples in the measurement loop */
#define kDefaultSampleDelayMS   500

/* Message output level flags - combine with | */
#define TMF882X_MSG_INFO    0x01
#define TMF882X_MSG_DEBUG   0x02
#define TMF882X_MSG_ERROR   0x04
#define TMF882X_MSG_ALL     0x07
#define TMF882X_MSG_NONE    0x00

/*
 * User callback types.
 *
 * The AMS SDK delivers results and events by calling tof_queue_msg(), which
 * then dispatches to whichever callback the user has registered in the
 * tmf882x_dev_t struct.
 */

/* Called with each new distance measurement result */
typedef void (*TMF882XMeasurementHandler)(struct tmf882x_msg_meas_results *);

/* Called with raw histogram data */
typedef void (*TMF882XHistogramHandler)(struct tmf882x_msg_histogram *);

/* Called with per-measurement statistics */
typedef void (*TMF882XStatsHandler)(struct tmf882x_msg_meas_stats *);

/* Called when the SDK reports an error */
typedef void (*TMF882XErrorHandler)(struct tmf882x_msg_error *);

/* Called for every SDK message - alternative to the specific handlers above */
typedef void (*TMF882XMessageHandler)(struct tmf882x_msg *);

/*
 * tmf882x_dev_t
 *
 * Replaces the QwDevTMF882X C++ class. Holds all device state that was
 * previously stored in the class private members.
 *
 * Declare one of these and pass its address to every tmf882x_* function.
 * Zero-initialize before use:
 *
 *   tmf882x_dev_t dev = {0};
 *   dev.i2c_addr = kDefaultTMF882XAddress;
 *   dev.sample_delay_ms = kDefaultSampleDelayMS;
 */
typedef struct tmf882x_dev {

    /* Zephyr I2C bus handle - set before calling tmf882x_init() */
    const struct device *i2c_bus;

    /* I2C 7-bit address of the sensor */
    uint8_t addr;

    /* AMS SDK context - opaque to the caller */
    struct tmf882x_tof tof;

    /* true once tmf882x_init() has completed successfully */
    bool initialized;

    /* Delay between poll iterations in the measurement loop (ms) */
    uint16_t sample_delay_ms;

    /* Bitmask controlling which SDK message types are printed.
     * Combine TMF882X_MSG_* flags. */
    uint8_t output_settings;

    /* When true, extra SDK debug output is enabled */
    bool debug;

    /* --- internal measurement loop state --- */

    /* Set to true to break out of the measurement loop */
    bool stop_measuring;

    /* Running count of measurements taken in the current loop */
    uint16_t n_measurements;

    /* Pointer to the most recent measurement result (owned by the SDK) */
    struct tmf882x_msg_meas_results *last_measurement;

    /* --- user-supplied callback pointers --- */

    /* Receives each distance measurement frame */
    TMF882XMeasurementHandler on_measurement;

    /* Receives histogram frames */
    TMF882XHistogramHandler on_histogram;

    /* Receives per-frame statistics */
    TMF882XStatsHandler on_stats;

    /* Receives SDK error messages */
    TMF882XErrorHandler on_error;

    /* Receives every SDK message (overrides the specific callbacks above
     * if set) */
    TMF882XMessageHandler on_message;

} tmf882x_dev_t;


/**
 * @brief Connect to the TMF882x, upload firmware, and transition the device
 *        into application mode; must be called before any other function
 *
 * @param[in,out] dev   pointer to a zero-initialized tmf882x_dev_t with
 *                      i2c_bus and addr already set
 *
 * @return true on success, false on failure
 */
bool initializeTMF882x(tmf882x_dev_t *dev);

/**
 * @brief Probe the I2C bus to verify that the sensor is present and
 *        responding; does not require prior initialization
 *
 * @param[in] dev   pointer to device context
 *
 * @return true if the sensor ACKs, false otherwise
 */
bool tmf882x_is_connected(tmf882x_dev_t *dev);

/**
 * @brief Change the sensor's I2C slave address at runtime; the device must
 *        be initialized before calling this function
 *
 * @param[in,out] dev     pointer to device context
 * @param[in]     address new 7-bit I2C address (0x08 - 0x77)
 *
 * @return true on success, false on failure
 */
bool tmf882x_set_i2c_address(tmf882x_dev_t *dev, uint8_t address);

/**
 * @brief Return the current 7-bit I2C address stored in the device context
 *
 * @param[in] dev   pointer to device context
 *
 * @return current 7-bit I2C address, or 0 if dev is NULL
 */
uint8_t tmf882x_get_i2c_address(tmf882x_dev_t *dev);

/**
 * @brief Read the firmware version string from the connected sensor
 *
 * @param[in]  dev        pointer to device context
 * @param[out] p_version  buffer to receive the null-terminated version string
 * @param[in]  vlen       size of the p_version buffer in bytes
 *
 * @return true on success, false on failure
 */
bool tmf882x_get_application_version(tmf882x_dev_t *dev, char *p_version, uint8_t vlen);

/**
 * @brief Read the hardware unique ID from the connected sensor
 *
 * @param[in]  dev   pointer to device context
 * @param[out] uid   struct to receive the device UID
 *
 * @return true on success, false on failure
 */
bool tmf882x_get_device_uid(tmf882x_dev_t *dev, struct tmf882x_mode_app_dev_UID *uid);

/**
 * @brief Upload a firmware binary image to the sensor; called automatically
 *        by initializeTMF882x() - use directly only when loading a custom
 *        or updated AMS firmware image
 *
 * @param[in] dev           pointer to device context
 * @param[in] firmware_bin  byte array containing the firmware image
 * @param[in] length        length of the firmware array in bytes
 *
 * @return true on success, false on failure
 */
bool tmf882x_load_firmware(tmf882x_dev_t *dev, const unsigned char *firmware_bin,
                            unsigned long length);

/**
 * @brief Start the measurement loop and block until req_measurements have
 *        been taken, timeout_ms elapses, or tmf882x_stop_measuring() is
 *        called from within a callback; at least one of req_measurements,
 *        timeout_ms, or a registered callback must be set
 *
 * @param[in] dev               pointer to device context
 * @param[in] req_measurements  number of measurements to take (0 = no limit)
 * @param[in] timeout_ms        time limit in milliseconds (0 = no timeout)
 *
 * @return number of measurements taken, or -1 on error
 */
int tmf882x_start_measuring(tmf882x_dev_t *dev, uint32_t req_measurements,
                              uint32_t timeout_ms);

/**
 * @brief Take exactly one measurement and return the result; convenience
 *        wrapper around tmf882x_start_measuring() with req_measurements = 1
 *
 * @param[in]  dev        pointer to device context
 * @param[out] results    struct to receive the measurement data
 * @param[in]  timeout_ms time limit in milliseconds (0 = no timeout)
 *
 * @return 1 on success, -1 on error
 */
int tmf882x_start_measuring_single(tmf882x_dev_t *dev,
                                    struct tmf882x_msg_meas_results *results,
                                    uint32_t timeout_ms);

/**
 * @brief Signal the measurement loop to stop; intended to be called from
 *        within a user-registered measurement or message callback
 *
 * @param[in] dev   pointer to device context
 */
void tmf882x_stop_measuring(tmf882x_dev_t *dev);

/**
 * @brief Run the AMS factory calibration routine and store the resulting
 *        calibration data in the provided struct
 *
 * @param[in]  dev        pointer to device context
 * @param[out] tof_calib  struct to receive the calibration result
 *
 * @return true on success, false on failure
 */
bool tmf882x_factory_calibration(tmf882x_dev_t *dev,
                                   struct tmf882x_mode_app_calib *tof_calib);

/**
 * @brief Write previously obtained calibration data to the sensor
 *
 * @param[in] dev        pointer to device context
 * @param[in] tof_calib  calibration data to apply
 *
 * @return true on success, false on failure
 */
bool tmf882x_set_calibration(tmf882x_dev_t *dev,
                               struct tmf882x_mode_app_calib *tof_calib);

/**
 * @brief Read the current calibration data from the sensor
 *
 * @param[in]  dev        pointer to device context
 * @param[out] tof_calib  struct to receive the calibration data
 *
 * @return true on success, false on failure
 */
bool tmf882x_get_calibration(tmf882x_dev_t *dev,
                               struct tmf882x_mode_app_calib *tof_calib);

/**
 * @brief Read the current device configuration from the sensor
 *
 * @param[in]  dev        pointer to device context
 * @param[out] tof_config struct to receive the configuration
 *
 * @return true on success, false on failure
 */
bool tmf882x_get_config(tmf882x_dev_t *dev, struct tmf882x_mode_app_config *tof_config);

/**
 * @brief Write a configuration struct to the sensor
 *
 * @param[in] dev        pointer to device context
 * @param[in] tof_config configuration values to apply
 *
 * @return true on success, false on failure
 */
bool tmf882x_set_config(tmf882x_dev_t *dev, struct tmf882x_mode_app_config *tof_config);

/**
 * @brief Return the ID of the currently active SPAD map
 *
 * @param[in] dev   pointer to device context
 *
 * @return active SPAD map ID (> 0), or 0 on error
 */
uint8_t tmf882x_get_current_spad_map(tmf882x_dev_t *dev);

/**
 * @brief Select a predefined SPAD map by ID
 *
 * @param[in] dev      pointer to device context
 * @param[in] id_spad  SPAD map ID to activate
 *
 * @return true on success, false on failure
 */
bool tmf882x_set_current_spad_map(tmf882x_dev_t *dev, uint8_t id_spad);

/**
 * @brief Read the full SPAD configuration from the sensor
 *
 * @param[in]  dev      pointer to device context
 * @param[out] tof_spad struct to receive the SPAD configuration
 *
 * @return true on success, false on failure
 */
bool tmf882x_get_spad_config(tmf882x_dev_t *dev,
                               struct tmf882x_mode_app_spad_config *tof_spad);

/**
 * @brief Write a custom SPAD configuration to the sensor
 *
 * @param[in] dev      pointer to device context
 * @param[in] tof_spad SPAD configuration to apply
 *
 * @return true on success, false on failure
 */
bool tmf882x_set_spad_config(tmf882x_dev_t *dev,
                               struct tmf882x_mode_app_spad_config *tof_spad);

/**
 * @brief Set the inter-poll delay used in the measurement loop
 *
 * @param[in] dev       pointer to device context
 * @param[in] delay_ms  delay in milliseconds (must be > 0)
 */
void tmf882x_set_sample_delay(tmf882x_dev_t *dev, uint16_t delay_ms);

/**
 * @brief Return the current inter-poll delay used in the measurement loop
 *
 * @param[in] dev   pointer to device context
 *
 * @return current delay in milliseconds
 */
uint16_t tmf882x_get_sample_delay(tmf882x_dev_t *dev);

/**
 * @brief Enable or disable verbose SDK debug output
 *
 * @param[in] dev     pointer to device context
 * @param[in] enable  true to enable debug output, false to disable
 */
void tmf882x_dev_set_debug(tmf882x_dev_t *dev, bool enable);

/**
 * @brief Set which SDK message types are forwarded to the log; pass a
 *        bitwise OR of TMF882X_MSG_* flags, or TMF882X_MSG_NONE to silence
 *        all output
 *
 * @param[in] dev   pointer to device context
 * @param[in] msg   bitmask of TMF882X_MSG_* flags
 */
void tmf882x_set_message_level(tmf882x_dev_t *dev, uint8_t msg);

/**
 * @brief Return the current message output bitmask
 *
 * @param[in] dev   pointer to device context
 *
 * @return current TMF882X_MSG_* bitmask
 */
uint8_t tmf882x_get_message_level(tmf882x_dev_t *dev);

/* Internal / shim interface - called by sfe_zephyr_shim.c to route SDK
 * callbacks back into the device context. Do not call from application code. */

/**
 * @brief Dispatch an incoming AMS SDK message to the appropriate user
 *        callback registered in dev; called from tof_queue_msg() in the shim
 *
 * @param[in] dev   pointer to device context
 * @param[in] msg   message received from the AMS SDK
 *
 * @return 0 on success, -1 on error
 */
int32_t tmf882x_sdk_msg_handler(tmf882x_dev_t *dev, struct tmf882x_msg *msg);

/**
 * @brief Write a block of bytes to a sensor register over I2C; called from
 *        the shim layer to service AMS SDK write requests
 *
 * @param[in] dev     pointer to device context
 * @param[in] reg     register address to write to
 * @param[in] data    data bytes to write
 * @param[in] length  number of bytes to write
 *
 * @return 0 on success, -1 on error
 */
int32_t tmf882x_write_register_region(tmf882x_dev_t *dev, uint8_t reg,
                                       uint8_t *data, uint16_t length);

/**
 * @brief Read a block of bytes from a sensor register over I2C; called from
 *        the shim layer to service AMS SDK read requests
 *
 * @param[in]  dev     pointer to device context
 * @param[in]  reg     register address to read from
 * @param[out] data    buffer to store the received bytes
 * @param[in]  length  number of bytes to read
 *
 * @return 0 on success, -1 on error
 */
int32_t tmf882x_read_register_region(tmf882x_dev_t *dev, uint8_t reg,
                                      uint8_t *data, uint16_t length);
