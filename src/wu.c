/*
 * Copyright 2019~2024, 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

/* -------------------------------------------------------------------------- */
/*                              Includes                                      */
/* -------------------------------------------------------------------------- */

#include <zephyr/bluetooth/gatt.h>
#include <stddef.h>
#include <string.h>
#include <errno.h>
#include "wu.h"
#include "tmf882x_zephyr.h"

/* -------------------------------------------------------------------------- */
/*                              Variable                                      */
/* -------------------------------------------------------------------------- */

static bt_gatt_wu_state_t s_wu_state;

/* -------------------------------------------------------------------------- */
/*                              Functions                                     */
/* -------------------------------------------------------------------------- */
void rx_wu_printf(const char *string)
{
    int len = 0;
    if (string == NULL)
    {
        return;
    }
    
    len = snprintf(tx_buf, MSG_SIZE, "%s", string);

    if (len > 0 && len < MSG_SIZE) 
    {
        k_msgq_put(&uart_msgq, tx_buf, K_NO_WAIT);
    }

}

void bt_gatt_wu_init(char *name, char *serial_no, bt_gatt_wu_config_t *config)
{
	s_wu_state.config              = *config;
	s_wu_state.name                = name;
	s_wu_state.serial_no           = serial_no;
	s_wu_state.read_stream_ccc_cfg = 0;
}

static void bt_gatt_wu_write_response(struct bt_conn *conn, uint8_t err, struct bt_gatt_write_params *params)
{
	/* Write response, do nothing */
}

/*
* Rx callback to send the received uart stream over GATT
*/
static int bt_gatt_wu_write(void *param, uint8_t *buffer, ssize_t length)
{
	bt_gatt_wu_peer_state_t *state = (bt_gatt_wu_peer_state_t *)param;
	int                      ret   = -1;
	uint16_t                 mtu   = bt_gatt_get_mtu(state->conn);
	uint16_t                 len   = 0;
	int                      sent  = 0;

	while (length > 0U) {
		len    = length > (mtu - 3) ? mtu - 3 : length;
		length = length - len; 
		if (state->discoverPermission & BT_GATT_CHRC_WRITE_WITHOUT_RESP) {
			ret = bt_gatt_write_without_response(state->conn, state->discoverWriteHandle, &buffer[sent], len, 0);
			if (ret >= 0) {
				sent += (int)len;
			} else {
				break;
			}
		} else if (state->discoverPermission & BT_GATT_CHRC_WRITE) {
			state->writeParams.data   = (const void *)&buffer[sent];
			state->writeParams.length = len;
			state->writeParams.handle = state->discoverWriteHandle;
			state->writeParams.offset = 0;
			state->writeParams.func   = bt_gatt_wu_write_response;
			ret                       = bt_gatt_write(state->conn, &state->writeParams);
			if (ret >= 0) {
				sent += (int)len;
			} else {
				break;
			}
		} else {
			break;
		}
	}

	return sent;
}

/* 
* Handle Service Discovery events 
*/
static uint8_t bt_gatt_wu_discovery_service(struct bt_conn                 *conn,
											const struct bt_gatt_attr      *attr,
											struct bt_gatt_discover_params *params)
{
	int err;

	if (!attr) {
		printf("Discover complete\n");
		memset(params, 0, sizeof(*params));
		return BT_GATT_ITER_STOP;
	}

	printf("[ATTRIBUTE] handle %u\n", attr->handle);

	if (!bt_uuid_cmp(s_wu_state.peer.discoverParams.uuid, WIRELESS_UART_SERVICE)) {
		memcpy(&s_wu_state.peer.serivceDiscoveryUuid, WIRELESS_UART_STREAM,
			   sizeof(s_wu_state.peer.serivceDiscoveryUuid));
		s_wu_state.peer.discoverParams.uuid         = &s_wu_state.peer.serivceDiscoveryUuid.uuid;
		s_wu_state.peer.discoverParams.start_handle = attr->handle + 1;
		s_wu_state.peer.discoverParams.type         = BT_GATT_DISCOVER_CHARACTERISTIC;
		err = bt_gatt_discover(conn, &s_wu_state.peer.discoverParams);
		if (err) {
			printf("Discover stream write service failed (err %d)\n", err);
		}
	} else if (!bt_uuid_cmp(s_wu_state.peer.discoverParams.uuid, WIRELESS_UART_STREAM)) {
		struct bt_gatt_chrc *gattChrc = (struct bt_gatt_chrc *)attr->user_data;

		s_wu_state.peer.discoverPermission  = gattChrc->properties;
		s_wu_state.peer.discoverWriteHandle = attr->handle + 1;
	} else {
		/* Do Nothing */
	}

	rx_wu_printf("TMF882x ready to measure\n");

	return BT_GATT_ITER_STOP;
}

/*
* Start Service Discovery
*/
static void bt_gatt_wu_start_service_discovery(struct bt_conn *conn)
{
	int err;

	memcpy(&s_wu_state.peer.serivceDiscoveryUuid, WIRELESS_UART_SERVICE, sizeof(s_wu_state.peer.serivceDiscoveryUuid));
	s_wu_state.peer.discoverParams.uuid         = &s_wu_state.peer.serivceDiscoveryUuid.uuid;
	s_wu_state.peer.discoverParams.func         = bt_gatt_wu_discovery_service;
	s_wu_state.peer.discoverParams.start_handle = 0x0001;
	s_wu_state.peer.discoverParams.end_handle   = 0xffff;
	s_wu_state.peer.discoverParams.type         = BT_GATT_DISCOVER_PRIMARY;

#if defined(CONFIG_BT_GATT_CLIENT)
	err = bt_gatt_discover(conn, &s_wu_state.peer.discoverParams);
	if (err) {
		printf("Discover failed(err %d)\n", err);
		return;
	}
#endif
}

static void bt_gatt_wu_get_mtu_callback(struct bt_conn *conn, uint8_t err, struct bt_gatt_exchange_params *params)
{
	if (err) {
		printf("GATT MTU exchange response failed (err %u)\n", err);
	} else {
		printf("GATT MTU exchanged: %d\n", bt_gatt_get_mtu(conn));
	}

	bt_gatt_wu_start_service_discovery(conn);
}

void bt_gatt_wu_connected(struct bt_conn *conn)
{
	int err;

	s_wu_state.peer.conn                = conn;
	s_wu_state.peer.exchangeParams.func = bt_gatt_wu_get_mtu_callback;
	err                                 = bt_gatt_exchange_mtu(conn, &s_wu_state.peer.exchangeParams);
	if (err) {
		printf("Exchange GATT mtu failed (err %d)\n", err);
	}
}

void bt_gatt_wu_disconnected(struct bt_conn *conn)
{
	s_wu_state.peer.discoverWriteHandle = 0;
	s_wu_state.peer.discoverPermission  = 0;
	s_wu_state.peer.conn                = NULL;
	s_wu_state.read_stream_ccc_cfg      = 0;
}

/*
* Handles UART Transmit callback.
*/
static ssize_t bt_gatt_wu_write_stream(struct bt_conn            *conn,
									   const struct bt_gatt_attr *attr,
									   const void                *buf,
									   uint16_t                   len,
									   uint16_t                   offset,
									   uint8_t                    flags)
{
	s_wu_state.config.tx_callback(conn, (uint8_t *)buf, len); 
	return 0;
}

/* Wireless Uart Service Declaration */
BT_GATT_SERVICE_DEFINE(
	wirelessUart,
	BT_GATT_PRIMARY_SERVICE(WIRELESS_UART_SERVICE),

	BT_GATT_CHARACTERISTIC(WIRELESS_UART_STREAM,
						   BT_GATT_CHRC_WRITE_WITHOUT_RESP,
						   BT_GATT_PERM_WRITE,
						   NULL,
						   bt_gatt_wu_write_stream,
						   NULL));


void bt_wu_send_uart_stream(void){ 

	if (s_wu_state.peer.discoverWriteHandle) {
		(void)s_wu_state.config.rx_callback(s_wu_state.peer.conn, bt_gatt_wu_write, &s_wu_state.peer);
	}
}
