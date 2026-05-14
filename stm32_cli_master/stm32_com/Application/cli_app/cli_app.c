#include "cli_app.h"
#include <string.h>
#include "command_router.h"
#include "console_port.h"
#include "ringbuffer.h"
#include "system_time_port.h"

#define CLI_APP_RX_BUFFER_SIZE 128U
#define CLI_APP_LINE_SIZE 80U
#define CLI_APP_WRITE_TIMEOUT_MS 50U

typedef struct {
    uint8_t connected;
    uint32_t rx_bytes;
    uint32_t rx_lines;
    uint32_t rx_errors;
    uint32_t last_rx_ms;
} cli_link_status_t;

static uint8_t g_rx_storage[CLI_APP_RX_BUFFER_SIZE];
static ringbuffer_t g_rx_buffer;
static char g_line[CLI_APP_LINE_SIZE];
static uint8_t g_line_len;
static cli_link_status_t g_link_status;

static void write_raw(const char *text)
{
    size_t len;

    if (text != 0) {
        len = strlen(text);
        (void)console_port_write((const uint8_t *)text, (uint16_t)len, CLI_APP_WRITE_TIMEOUT_MS);
    }
}

void cli_app_write(const char *text)
{
    write_raw(text);
}

static void execute_current_line(void)
{
    if (g_line_len == 0U) {
        return;
    }

    g_line[g_line_len] = '\0';
    g_link_status.rx_lines++;
    write_raw("\r\n");
    (void)command_router_execute(g_line);
    g_line_len = 0;
    write_raw("> ");
}

void cli_app_init(void)
{
    g_line_len = 0;
    memset(&g_link_status, 0, sizeof(g_link_status));
    g_link_status.connected = 1;
    ringbuffer_init(&g_rx_buffer, g_rx_storage, sizeof(g_rx_storage));
    command_router_init();
    write_raw("\r\nstm32 px4-like commander ready\r\n> ");
}

void cli_app_rx_byte(uint8_t byte)
{
    g_link_status.rx_bytes++;
    g_link_status.last_rx_ms = system_time_port_get_ms();

    if (ringbuffer_push(&g_rx_buffer, byte) == 0U) {
        g_link_status.rx_errors++;
    }
}

void cli_app_update(void)
{
    uint8_t byte;

    while (ringbuffer_pop(&g_rx_buffer, &byte) != 0U) {
        if ((byte == '\r') || (byte == '\n') || (byte == '\0') || (byte == ';')) {
            execute_current_line();
        } else if ((byte == 0x08U) || (byte == 0x7FU)) {
            if (g_line_len > 0U) {
                g_line_len--;
                write_raw("\b \b");
            }
        } else if (g_line_len < (CLI_APP_LINE_SIZE - 1U)) {
            g_line[g_line_len++] = (char)byte;
        } else {
            g_line_len = 0;
            g_link_status.rx_errors++;
            write_raw("\r\nerr: line too long\r\n> ");
        }
    }
}
