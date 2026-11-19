// sfe_shim.cpp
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
//
////////////////////////////////////////////////////////////////////////////////////////
// 
// The AMS SDK architecture defines a "shim" pattern that is used to provide 
// the SDK functionality in a platform independent manner. This file
// implements the needed interface functions for Arduino.
//
// Note - This is a C++ file, but the functions implemented are C interfaces.
//        This is needed because the AMS SDK is in C, but Arduino is C++

 /* 
  * Original source:
  * https://github.com/sparkfun/SparkFun_Qwiic_TMF882X_Arduino_Library/blob/main/src/inc/sfe_shim.h
  * 
  *  * Modifications:
  * - Converted from C++ to C.
  * - Replaced Arduino/C++ includes with Zephyr equivalents (zephyr/kernel.h,
  *   zephyr/logging/log.h, zephyr/drivers/i2c.h).
  * - tof_i2c_read, tof_i2c_write: replaced QwDevTMF882X::readRegisterRegion /
  *   writeRegisterRegion with direct Zephyr i2c_write_read / i2c_write calls.
  * - tof_queue_msg: replaced QwDevTMF882X::sdkMessageHandler with
  *   tmf882x_sdk_msg_handler(DEV(pTarget), msg).
 */


#pragma once

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

struct tmf882x_msg;

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Log an informational message from the AMS SDK; routes to the
 *        Zephyr logging subsystem at INFO level
 *
 * @param[in] pTarget   opaque pointer to the device context (tmf882x_dev_t)
 * @param[in] fmt       printf-style format string
 * @param[in] ...       variadic arguments matching the format string
 */
void tof_info(void *pTarget, const char *fmt, ...);

/**
 * @brief Log a debug message from the AMS SDK; routes to the Zephyr
 *        logging subsystem at DEBUG level
 *
 * @param[in] pTarget   opaque pointer to the device context (tmf882x_dev_t)
 * @param[in] fmt       printf-style format string
 * @param[in] ...       variadic arguments matching the format string
 */
void tof_dbg(void *pTarget, const char *fmt, ...);

/**
 * @brief Log an error message from the AMS SDK; routes to the Zephyr
 *        logging subsystem at ERROR level
 *
 * @param[in] pTarget   opaque pointer to the device context (tmf882x_dev_t)
 * @param[in] fmt       printf-style format string
 * @param[in] ...       variadic arguments matching the format string
 */
void tof_err(void *pTarget, const char *fmt, ...);

/**
 * @brief Read a block of bytes from a sensor register over I2C; called by
 *        the AMS SDK to service register read requests
 *
 * @param[in]  pTarget   opaque pointer to the device context (tmf882x_dev_t)
 * @param[in]  reg       register address to read from
 * @param[out] buf       buffer to store the received bytes
 * @param[in]  len       number of bytes to read
 *
 * @return 0 on success, negative error code on failure
 */
int32_t tof_i2c_read(void *pTarget, uint8_t reg, uint8_t *buf, int32_t len);

/**
 * @brief Write a block of bytes to a sensor register over I2C; called by
 *        the AMS SDK to service register write requests
 *
 * @param[in] pTarget   opaque pointer to the device context (tmf882x_dev_t)
 * @param[in] reg       register address to write to
 * @param[in] buf       data bytes to write
 * @param[in] len       number of bytes to write
 *
 * @return 0 on success, negative error code on failure
 */
int32_t tof_i2c_write(void *pTarget, uint8_t reg, const uint8_t *buf, int32_t len);

/**
 * @brief Write a single byte value to a sensor register over I2C
 *
 * @param[in] pTarget   opaque pointer to the device context (tmf882x_dev_t)
 * @param[in] reg       register address to write to
 * @param[in] val       byte value to write
 *
 * @return 0 on success, negative error code on failure
 */
int32_t tof_set_register(void *pTarget, uint8_t reg, uint8_t val);

/**
 * @brief Read a single byte value from a sensor register over I2C
 *
 * @param[in]  pTarget   opaque pointer to the device context (tmf882x_dev_t)
 * @param[in]  reg       register address to read from
 * @param[out] val       pointer to store the received byte
 *
 * @return 0 on success, negative error code on failure
 */
int32_t tof_get_register(void *pTarget, uint8_t reg, uint8_t *val);

/**
 * @brief Dispatch an AMS SDK message to the user-registered callbacks inside
 *        the device context; called by the SDK on each new measurement, error,
 *        histogram, or statistics event
 *
 * @param[in] pTarget   opaque pointer to the device context (tmf882x_dev_t)
 * @param[in] msg       pointer to the SDK message structure to dispatch
 *
 * @return 0 on success, -1 on error
 */
int32_t tof_queue_msg(void *pTarget, struct tmf882x_msg *msg);

/**
 * @brief Block execution for the specified number of microseconds; called by
 *        the AMS SDK when a precise delay is required during device operations
 *
 * @param[in] pTarget   opaque pointer to the device context (unused)
 * @param[in] usec      duration to sleep in microseconds
 */
void tof_usleep(void *pTarget, uint32_t usec);

/**
 * @brief Populate a POSIX timespec struct with the current system uptime;
 *        used by the AMS SDK for clock-correction and timestamp calculations
 *
 * @param[out] ts   pointer to the timespec struct to fill
 */
void tof_get_timespec(struct timespec *ts);


#ifdef __cplusplus
}
#endif
