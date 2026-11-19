/*
 * Copyright 2019~2024, 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/__assert.h>
#include <string.h>

#include "wireless_uart.h"
#include "tmf882x_zephyr.h"
#include <zephyr/pm/pm.h>
#include <zephyr/sys/printk.h>

#define STACKSIZE 4096
#define PRIORITY 1

K_THREAD_DEFINE(tmf882x_sensor_thread_id, STACKSIZE, tmf882x_thread, NULL, NULL, NULL,
		PRIORITY, 0, 0);

int main(void)
{
    wireless_uart_start();

    return 0;
}

void tmf882x_sensor_thread (void) 
{
    int err;
    err = tmf882x_thread();
    if(err){
        printk("Error initialiting sensor thread\n");
    }
}
