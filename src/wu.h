/*
 * Copyright 2019~2024, 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#ifndef __WU_H__
#define __WU_H__

#ifdef __cplusplus
extern "C" {
#endif

/* -------------------------------------------------------------------------- */
/*                               Define                                       */
/* -------------------------------------------------------------------------- */

#define WIRELESS_UART_SERVICE_UUID \
	0xE0, 0x1C, 0x4B, 0x5E, 0x1E, 0xEB, 0xA1, 0x5C, 0xEE, 0xF4, 0x5E, 0xBA, 0x00, 0x01, 0xFF, 0x01
#define WIRELESS_UART_SERVICE BT_UUID_DECLARE_128(WIRELESS_UART_SERVICE_UUID)

#define WIRELESS_UART_STREAM \
	BT_UUID_DECLARE_128(0xE0, 0x1C, 0x4B, 0x5E, 0x1E, 0xEB, 0xA1, 0x5C, 0xEE, 0xF4, 0x5E, 0xBA, 0x01, 0x01, 0xFF, 0x01)

typedef int (*bt_gatt_wu_rx_response_t)(void *param, uint8_t *buffer, ssize_t length);
typedef int (*bt_gatt_wu_rx_t)(struct bt_conn *conn, bt_gatt_wu_rx_response_t response, void *param); 
typedef int (*bt_gatt_wu_tx_t)(struct bt_conn *conn, uint8_t *buffer, ssize_t length);

/* -------------------------------------------------------------------------- */
/*                               Structure                                    */
/* -------------------------------------------------------------------------- */
typedef struct _bt_gatt_wu_config {
	bt_gatt_wu_rx_t rx_callback; // serial terminal -> phone 
	bt_gatt_wu_tx_t tx_callback; // phone -> serial terminal
} bt_gatt_wu_config_t;

typedef struct _bt_gatt_wu_peer_state {
	struct bt_conn                *conn;
	struct bt_uuid_128             serivceDiscoveryUuid;
	struct bt_gatt_exchange_params exchangeParams;
	struct bt_gatt_discover_params discoverParams;
	struct bt_gatt_write_params    writeParams;
	volatile uint8_t               discoverWriteHandle;
	volatile uint8_t               discoverPermission;
} bt_gatt_wu_peer_state_t;

typedef struct _bt_gatt_wu_state {
	char                   *name;
	char                   *serial_no;
	bt_gatt_wu_config_t     config;
	bt_gatt_wu_peer_state_t peer;
	volatile uint8_t        read_stream_ccc_cfg;
} bt_gatt_wu_state_t;


/* -------------------------------------------------------------------------- */
/*                             Function prototypes                            */
/* -------------------------------------------------------------------------- */

/**
 * @brief Initializes wireless UART with device information and configuration.
 *
 * @param name 		Device name.
 * @param serial_no Device serial number.
 * @param config    Pointer to the wireless UART configuration structure.
 */
void bt_gatt_wu_init(char *name, char *serial_no, bt_gatt_wu_config_t *config);

/**
 * @brief Initializes Wireless UART connection state and starts MTU exchange.
 * @param[in] conn Pointer to the active Bluetooth connection
 */
void bt_gatt_wu_connected(struct bt_conn *conn);

/**
 * @brief Clears Wireless UART peer connection and discovery state on disconnect.
 * 
 * @param[in] conn Pointer to the active Bluetooth connection
 */
void bt_gatt_wu_disconnected(struct bt_conn *conn);

/**
 * @brief  Send the received serial uart stream over GATT
 */
void bt_wu_send_uart_stream(void);

/**
 * @brief Format and send a string over BLE Wireless UART to the connected
 *        central device
 *
 * @param[in] string   printf-style format string
 */
void rx_wu_printf(const char *string);

#ifdef __cplusplus
}
#endif

#endif /* __WU_H__ */

