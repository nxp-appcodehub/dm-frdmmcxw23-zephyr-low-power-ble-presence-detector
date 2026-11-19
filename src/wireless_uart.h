/*
 * Copyright 2019~2024, 2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __WIRELESS_UART__H__
#define __WIRELESS_UART__H__

#ifdef __cplusplus
extern "C" {
#endif

/* -------------------------------------------------------------------------- */
/*                             Function prototypes                            */
/* -------------------------------------------------------------------------- */

void wireless_uart_start(void);

extern struct k_sem ble_connected_sem;


#ifdef __cplusplus
}
#endif

#endif /* __WIRELESS_UART__H__ */

