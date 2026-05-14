#include "device_io.h"
#include <string.h>
#include "device_log.h"
#include "i2c_port.h"
#include "led_status_msg.h"
#include "message_manager.h"
#include "protocol.h"
#include "protocol_service.h"
#include "request_service.h"
#include "ringbuffer.h"
#include "spi_port.h"
#include "transport_manager.h"

#define SLAVE_FRAME_LEN 11U
#define UART1_RX_BUFFER_SIZE 128U

static uint8_t g_uart1_rx_overflow;
static volatile uint8_t g_spi1_txrx_complete_pending;
static volatile uint8_t g_i2c1_rx_complete_pending;
static volatile uint8_t g_i2c1_tx_complete_pending;
static volatile uint8_t g_bus_error_pending;

static uint8_t g_uart1_rx_storage[UART1_RX_BUFFER_SIZE];
static ringbuffer_t g_uart1_rx_buffer;
static uint8_t g_spi1_rx_frame[SLAVE_FRAME_LEN];
static uint8_t g_spi1_tx_frame[SLAVE_FRAME_LEN];
static uint8_t g_i2c1_rx_frame[SLAVE_FRAME_LEN];
static uint8_t g_i2c1_tx_frame[SLAVE_FRAME_LEN];

void device_io_init(void)
{
    g_uart1_rx_overflow = 0;
    g_spi1_txrx_complete_pending = 0;
    g_i2c1_rx_complete_pending = 0;
    g_i2c1_tx_complete_pending = 0;
    g_bus_error_pending = 0;
    ringbuffer_init(&g_uart1_rx_buffer, g_uart1_rx_storage, sizeof(g_uart1_rx_storage));
    memset(g_spi1_rx_frame, 0, sizeof(g_spi1_rx_frame));
    memset(g_spi1_tx_frame, 0, sizeof(g_spi1_tx_frame));
    memset(g_i2c1_rx_frame, 0, sizeof(g_i2c1_rx_frame));
    memset(g_i2c1_tx_frame, 0, sizeof(g_i2c1_tx_frame));
}

static void service_uart1_rx_buffer(void)
{
    uint8_t byte;

    if (g_uart1_rx_overflow != 0U) {
        g_uart1_rx_overflow = 0;
        device_log_write("uart1 rx overflow\r\n");
    }

    while (ringbuffer_pop(&g_uart1_rx_buffer, &byte) != 0U) {
        protocol_service_feed_byte(BOARD_BUS_UART, 1, byte);
    }
}

static void prepare_led_status_response_buffers(void)
{
    led_status_msg_t led_status;
    uint8_t payload[LED_STATUS_MSG_SIZE];
    uint8_t frame[SLAVE_FRAME_LEN];
    uint8_t frame_len;

    if (message_manager_copy(TOPIC_LED_STATUS, &led_status, sizeof(led_status), 0) == 0U) {
        return;
    }

    request_service_encode_led_status_payload(&led_status, payload);

    frame_len = protocol_encode_frame(TOPIC_LED_STATUS, payload, LED_STATUS_MSG_SIZE, frame,
                                      sizeof(frame));

    if (frame_len == 0U) {
        return;
    }

    device_io_set_slave_response_frame(BOARD_BUS_SPI, 1, frame, frame_len, 0);
    device_io_set_slave_response_frame(BOARD_BUS_I2C, 1, frame, frame_len, 0);
}

void device_io_update(void)
{
    service_uart1_rx_buffer();

    if (g_spi1_txrx_complete_pending != 0U) {
        g_spi1_txrx_complete_pending = 0;
        protocol_service_feed_bytes(BOARD_BUS_SPI, 1, g_spi1_rx_frame, sizeof(g_spi1_rx_frame));
        memset(g_spi1_rx_frame, 0, sizeof(g_spi1_rx_frame));
        (void)spi_port_start_slave_transfer_it(1, g_spi1_tx_frame, g_spi1_rx_frame,
                                               sizeof(g_spi1_rx_frame));
    }

    if (g_i2c1_rx_complete_pending != 0U) {
        g_i2c1_rx_complete_pending = 0;
        protocol_service_feed_bytes(BOARD_BUS_I2C, 1, g_i2c1_rx_frame, sizeof(g_i2c1_rx_frame));
        memset(g_i2c1_rx_frame, 0, sizeof(g_i2c1_rx_frame));
    }

    if (g_i2c1_tx_complete_pending != 0U) {
        g_i2c1_tx_complete_pending = 0;
        (void)i2c_port_start_slave_receive_it(1, g_i2c1_rx_frame, sizeof(g_i2c1_rx_frame));
    }

    if (g_bus_error_pending != 0U) {
        g_bus_error_pending = 0;

        if (spi_port_is_slave(1) != 0U) {
            (void)spi_port_abort_it(1);
            (void)spi_port_start_slave_transfer_it(1, g_spi1_tx_frame, g_spi1_rx_frame,
                                                   sizeof(g_spi1_rx_frame));
        }

        (void)i2c_port_start_slave_receive_it(1, g_i2c1_rx_frame, sizeof(g_i2c1_rx_frame));
    }

    prepare_led_status_response_buffers();
}

void device_io_reset_bus(board_bus_t bus, uint8_t instance)
{
    if ((bus == BOARD_BUS_UART) && (instance == 1U)) {
        ringbuffer_init(&g_uart1_rx_buffer, g_uart1_rx_storage, sizeof(g_uart1_rx_storage));
        g_uart1_rx_overflow = 0;
    } else if ((bus == BOARD_BUS_SPI) && (instance == 1U)) {
        memset(g_spi1_rx_frame, 0, sizeof(g_spi1_rx_frame));
        g_spi1_txrx_complete_pending = 0;
    } else if ((bus == BOARD_BUS_I2C) && (instance == 1U)) {
        memset(g_i2c1_rx_frame, 0, sizeof(g_i2c1_rx_frame));
        g_i2c1_rx_complete_pending = 0;
        g_i2c1_tx_complete_pending = 0;
    }

    protocol_service_reset_bus(bus, instance);
}

void device_io_rx_byte(board_bus_t bus, uint8_t instance, uint8_t byte)
{
    if ((bus == BOARD_BUS_UART) && (instance == 1U)) {
        if (ringbuffer_push(&g_uart1_rx_buffer, byte) == 0U) {
            g_uart1_rx_overflow = 1;
        }
        return;
    }

    protocol_service_feed_byte(bus, instance, byte);
}

void device_io_rx_bytes(board_bus_t bus, uint8_t instance, const uint8_t *data, uint8_t len)
{
    protocol_service_feed_bytes(bus, instance, data, len);
}

uint8_t device_io_receive_frame(board_bus_t bus, uint8_t instance, uint8_t i2c_addr, uint8_t len)
{
    uint8_t rx_frame[PROTOCOL_FRAME_MAX_LEN];
    uint8_t ok = 0;

    if ((len == 0U) || (len > PROTOCOL_FRAME_MAX_LEN)) {
        return 0;
    }

    if (transport_manager_bus_enabled(bus, instance) == 0U) {
        device_log_write("rx blocked: bus disabled\r\n");
        return 0;
    }

    memset(rx_frame, 0, sizeof(rx_frame));

    if (bus == BOARD_BUS_SPI) {
        ok = spi_port_read(instance, rx_frame, len, request_service_timeout_ms());
    } else if (bus == BOARD_BUS_I2C) {
        ok = i2c_port_master_read(instance, i2c_addr, rx_frame, len,
                                  request_service_timeout_ms());
    } else {
        return 0;
    }

    if (ok == 0U) {
        return 0;
    }

    protocol_service_feed_bytes(bus, instance, rx_frame, len);
    return 1;
}

void device_io_slave_start(void)
{
    if (spi_port_is_slave(1) != 0U) {
        (void)spi_port_start_slave_transfer_it(1, g_spi1_tx_frame, g_spi1_rx_frame,
                                               sizeof(g_spi1_rx_frame));
    }

    (void)i2c_port_start_slave_receive_it(1, g_i2c1_rx_frame, sizeof(g_i2c1_rx_frame));
}

void device_io_spi_txrx_complete(uint8_t instance)
{
    if (instance == 1U) {
        g_spi1_txrx_complete_pending = 1;
    }
}

void device_io_i2c_rx_complete(uint8_t instance)
{
    if (instance == 1U) {
        g_i2c1_rx_complete_pending = 1;
    }
}

void device_io_i2c_tx_complete(uint8_t instance)
{
    if (instance == 1U) {
        g_i2c1_tx_complete_pending = 1;
    }
}

void device_io_bus_error(void)
{
    g_bus_error_pending = 1;
}

void device_io_set_slave_response_frame(board_bus_t bus, uint8_t instance,
                                        const uint8_t *frame, uint8_t frame_len,
                                        uint8_t start_i2c_tx)
{
    if ((frame == 0) || (frame_len > SLAVE_FRAME_LEN)) {
        return;
    }

    if ((bus == BOARD_BUS_SPI) && (instance == 1U)) {
        memset(g_spi1_tx_frame, 0, sizeof(g_spi1_tx_frame));
        memcpy(g_spi1_tx_frame, frame, frame_len);
    } else if ((bus == BOARD_BUS_I2C) && (instance == 1U)) {
        memset(g_i2c1_tx_frame, 0, sizeof(g_i2c1_tx_frame));
        memcpy(g_i2c1_tx_frame, frame, frame_len);
        if (start_i2c_tx != 0U) {
            (void)i2c_port_start_slave_transmit_it(1, g_i2c1_tx_frame,
                                                   sizeof(g_i2c1_tx_frame));
        }
    }
}
