/*
 * Copyright 2019~2024, 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#ifndef __SERIAL_H__
#define __SERIAL_H__

#include <zephyr/kernel.h>

/* -------------------------------------------------------------------------- */
/*                               Defines                                      */
/* -------------------------------------------------------------------------- */

#define MSG_SIZE 32

/* -------------------------------------------------------------------------- */
/*                             Shared variables                               */
/* -------------------------------------------------------------------------- */

extern char tx_buf[]; /* Buffer for serial data received from the message queue */
extern struct k_msgq uart_msgq; /* Message queue for incoming UART data */

/* -------------------------------------------------------------------------- */
/*                             Function prototypes                            */
/* -------------------------------------------------------------------------- */

/**
 * @brief Print a null-terminated string to the UART interface.
 *
 * @param buf Pointer to the null-terminated string to send.
 */
void serial_print(char *buf);

/**
 * @brief Initialize the serial UART interrupt and receive callback.
 *
 * @return 0 on success, non-zero on failure.
 */
int serial_uart_init(void);

#endif /* __SERIAL_H__ */
