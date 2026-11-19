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
 * https://github.com/sparkfun/SparkFun_Qwiic_TMF882X_Arduino_Library/blob/main/src/sfe_shim.cpp
 *
 * Modifications:
 * - Converted from C++ to C.
 * - Replaced Arduino/C++ includes with Zephyr equivalents (zephyr/kernel.h,
 *   zephyr/logging/log.h, zephyr/drivers/i2c.h).
 * - Added LOG_MODULE_REGISTER and DEV() cast macro replacing QwDevTMF882X* casts.
 * - tof_info, tof_dbg, tof_err: removed message-level gate; replaced sfe_output()
 *   with vsnprintf buffer routed to LOG_INF/LOG_DBG/LOG_ERR.
 * - tof_i2c_read, tof_i2c_write: replaced QwDevTMF882X::readRegisterRegion /
 *   writeRegisterRegion with direct Zephyr i2c_write_read / i2c_write calls.
 * - tof_queue_msg: replaced QwDevTMF882X::sdkMessageHandler with
 *   tmf882x_sdk_msg_handler(DEV(pTarget), msg).
 * pTarget is the tmf882x_dev_t * that was passed as 'priv' to tmf882x_init().
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/i2c.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

#include "sfe_zephyr_shim.h"
#include "qwiic_tmf882x_zephyr.h"
#include "sfe_zephyr.h"

LOG_MODULE_REGISTER(tmf882x_log, CONFIG_TMF882X_LOG_LEVEL); 


/* Cast helper - pTarget is always tmf882x_dev_t * (passed as priv to tmf882x_init) */
#define DEV(p) ((tmf882x_dev_t *)(p))

void tof_info(void *pTarget, const char *fmt, ...)
{
    (void)pTarget;
    char buf[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    LOG_INF("%s", buf);
}

void tof_dbg(void *pTarget, const char *fmt, ...)
{
    (void)pTarget;
    char buf[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    LOG_DBG("%s", buf);
}

void tof_err(void *pTarget, const char *fmt, ...)
{
    (void)pTarget;
    char buf[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    LOG_ERR("%s", buf);
}

int32_t tof_i2c_read(void *pTarget, uint8_t reg, uint8_t *buf, int32_t len)
{
    tmf882x_dev_t *dev = DEV(pTarget);
    return i2c_write_read(dev->i2c_bus, dev->addr, &reg, 1, buf, (uint32_t)len);
}

int32_t tof_i2c_write(void *pTarget, uint8_t reg, const uint8_t *buf, int32_t len)
{
    tmf882x_dev_t *dev = DEV(pTarget);
    uint8_t tx[len + 1];
    tx[0] = reg;
    memcpy(&tx[1], buf, (size_t)len);
    return i2c_write(dev->i2c_bus, tx, (uint32_t)(len + 1), dev->addr);
}

int32_t tof_set_register(void *pTarget, uint8_t reg, uint8_t val)
{
    return tof_i2c_write(pTarget, reg, &val, 1);
}

int32_t tof_get_register(void *pTarget, uint8_t reg, uint8_t *val)
{
    return tof_i2c_read(pTarget, reg, val, 1);
}

int32_t tof_queue_msg(void *pTarget, struct tmf882x_msg *msg)
{
    return tmf882x_sdk_msg_handler(DEV(pTarget), msg);
}

void tof_usleep(void* pTarget, uint32_t usec)
{
    sfe_usleep(usec);
}

void tof_get_timespec(struct timespec* ts)
{
    ts->tv_sec = sfe_millis();
    ts->tv_nsec = 0;
}
