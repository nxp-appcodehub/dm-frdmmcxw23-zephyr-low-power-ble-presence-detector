/*
 * Copyright 2019~2024, 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/* -------------------------------------------------------------------------- */
/*                                Includes                                    */
/* -------------------------------------------------------------------------- */

#include <zephyr/bluetooth/gatt.h>
#include "wu.h"
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <string.h>
#include "tmf882x_zephyr.h"
#include "serial.h"

/* -------------------------------------------------------------------------- */
/*                              Function Prototypes                           */
/* -------------------------------------------------------------------------- */

static void connected(struct bt_conn *conn, uint8_t err);
static void disconnected(struct bt_conn *conn, uint8_t reason);

#if CONFIG_BT_SMP
static void security_changed(struct bt_conn *conn, bt_security_t level, enum bt_security_err err);
static void auth_passkey_display(struct bt_conn *conn, unsigned int passkey);
static void auth_cancel(struct bt_conn *conn);
#endif

typedef struct _scan_dev_info_t {
	const bt_addr_le_t *addr;
	uint8_t             ad_type;
	uint8_t             ad_len;
	int8_t              rssi;
} scan_dev_info_t;

/* -------------------------------------------------------------------------- */
/*                            Variable                                        */
/* -------------------------------------------------------------------------- */

#define DEVICE_NAME CONFIG_BT_DEVICE_NAME
#define DEVICE_NAME_LEN (sizeof(DEVICE_NAME) - 1)

#if !defined(CONFIG_WU_CLIENT)
static const struct bt_data ad[] = { /* Data to be used in advertisement packets */
	BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
	BT_DATA_BYTES(BT_DATA_UUID128_SOME, WIRELESS_UART_SERVICE_UUID),
};
static const struct bt_data sd[] = { /* Data to be used in scan response packets */
	BT_DATA(BT_DATA_NAME_COMPLETE, DEVICE_NAME, DEVICE_NAME_LEN),
};
#endif

static struct bt_conn_cb conn_callbacks = {
	.connected    = connected,
	.disconnected = disconnected,
#if CONFIG_BT_SMP
	.security_changed = security_changed,
#endif
};

#if CONFIG_BT_SMP
static struct bt_conn_auth_cb auth_cb_display = {
	.passkey_display = auth_passkey_display,
	.passkey_entry   = NULL,
	.cancel          = auth_cancel,
};
#endif

extern char tx_buf[];
extern struct k_msgq uart_msgq;


K_SEM_DEFINE(ble_connected_sem, 0, 1);

static void adv_restart_work_handler(struct k_work *work)
{
    int err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_2, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
    if (err) {
        printk("Advertising failed to restart (error %d)\n", err);
    } else {
        printk("Advertising restarted\n");
    }
}
K_WORK_DEFINE(adv_restart_work, adv_restart_work_handler);

/* -------------------------------------------------------------------------- */
/*                              Functions                                     */
/* -------------------------------------------------------------------------- */

/*
* Handles connected event
*/
static void connected(struct bt_conn *conn, uint8_t err)
{
	char                addr[BT_ADDR_LE_STR_LEN];
	struct bt_conn_info info;

	bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

	if (err) {
		printk("Failed to connect %s (err %u)\n", addr, err);
	} else {
		err = bt_conn_get_info(conn, &info);
		if (err) {
			printk("Failed to get info");
			return;
		}

		switch (info.role) {
		case BT_HCI_ROLE_PERIPHERAL:
			printk("Connected to %s\n as Peripheral\n\r", addr);
			break;
		case BT_HCI_ROLE_CENTRAL:
			printk("Connected to %s\n as Central\n\r", addr);
			break;
		}

		bt_gatt_wu_connected(conn);

		printk("Connected to %s\n", addr);
		k_sem_give(&ble_connected_sem);   // unblock TMF882x thread


#if CONFIG_BT_SMP
		if (info.role == BT_HCI_ROLE_PERIPHERAL) {
			if (bt_conn_set_security(conn, BT_SECURITY_L2)) {
				printk("Failed to set security\n");
			}
		}
#endif
	}
}

/*
*  Handles disconnected event
*/
static void disconnected(struct bt_conn *conn, uint8_t reason)
{
	char addr[BT_ADDR_LE_STR_LEN];

	bt_gatt_wu_disconnected(conn);

	bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

	printk("Disconnected from %s (reason %u)\n", addr, reason);
	tmf882x_stop_measuring(&tmf882x);

	k_work_submit(&adv_restart_work);  

}


#if CONFIG_BT_SMP
static void security_changed(struct bt_conn *conn, bt_security_t level, enum bt_security_err err)
{
	char addr[BT_ADDR_LE_STR_LEN];

	bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

	printk("Security changed: %s level %u (error %d)\n", addr, level, err);
}

static void auth_passkey_display(struct bt_conn *conn, unsigned int passkey)
{
	char addr[BT_ADDR_LE_STR_LEN];

	bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

	printk("Passkey for %s: %06u\n", addr, passkey);
}

static void auth_cancel(struct bt_conn *conn)
{
	char addr[BT_ADDR_LE_STR_LEN];

	bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

	printk("Pairing cancelled: %s\n", addr);
}
#endif

/**
 * @brief Handles incoming Wireless UART stream data from a connected peer.
 *
 * @param conn Pointer to the active Bluetooth connection.
 * @param buffer Pointer to the received data buffer.
 * @param length Number of bytes received.
 *
 * @return 0 on success.
 */
static int wu_received_uart_stream(struct bt_conn *conn, uint8_t *buffer, ssize_t length)
{
	char addr[BT_ADDR_LE_STR_LEN];

	bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));
	printk("Data received from %s(length %d):", addr, length);
	for (int i = 0; i < length; i++) {
		printk("%c", ((uint8_t *)buffer)[i]);
	}
	printk("\r\n");
	process_rx_data((uint8_t)length-1, ((uint8_t *)buffer));

	return 0;

}

/**
 * @brief Sends buffered serial UART stream data over the Wireless UART GATT connection.
 *
 * @param conn Pointer to the active Bluetooth connection.
 * @param response Callback used to transmit the UART data.
 * @param param User-defined parameter passed to the response callback.
 *
 * @return Number of bytes sent, or negative value on error.
 */
static int wu_flush_uart_stream(struct bt_conn *conn, bt_gatt_wu_rx_response_t response, void *param) 
{
	ssize_t length  = strlen(tx_buf);

	int ret = -1;

	if (response != NULL) {
		ret = response(param, tx_buf, length);
	}

	return ret;
}

/**
 * @brief Callback for notifying that Bluetooth has been enabled.
 * 
 * @param error zero on success or (negative) error code otherwise.
 */
static void bt_ready(int error)
{
	bt_gatt_wu_config_t wuConfig;

	if (error) {
		printk("Bluetooth init failed (error %d)\n", error);
		return;
	}

	printk("Bluetooth initialized\n");

	wuConfig.tx_callback = wu_received_uart_stream;
	wuConfig.rx_callback = wu_flush_uart_stream;

	bt_gatt_wu_init("Wireless UART Demo", "WU1234567890", &wuConfig);

	bt_conn_cb_register(&conn_callbacks);

#if CONFIG_BT_SMP
	bt_conn_auth_cb_register(&auth_cb_display);
#endif

	error = bt_le_adv_start(BT_LE_ADV_CONN_FAST_2, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
	if (error) {
		printk("Advertising failed to start (error %d)\n", error);
		return;
	}
	printk("Advertising successfully started\n");
}

/*
 *  Application entry point.
 */
void wireless_uart_start(void)
{
	int err;

	printk("BLE Wireless UART start...\n");

	err = bt_enable(bt_ready);
	if (err) {
		printk("Bluetooth init failed (err %d)\n", err);
	}

	err = serial_uart_init();
	if (err) {
		printk("Serial init failed (err %d)\n", err);
	}

	/* Wait for sensor data */ 
	while (1) {
		if(k_msgq_get(&uart_msgq, &tx_buf, K_FOREVER) == 0)  
		{
			bt_wu_send_uart_stream();
		}
		
	}
}
