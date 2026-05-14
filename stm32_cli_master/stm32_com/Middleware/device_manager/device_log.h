#ifndef DEVICE_LOG_H
#define DEVICE_LOG_H

#include <stdint.h>
#include <string.h>
#include "console_port.h"

#define DEVICE_LOG_WRITE_TIMEOUT_MS 50U

static inline void device_log_write(const char *text)
{
    size_t len;

    if (text != 0) {
        len = strlen(text);
        (void)console_port_write((const uint8_t *)text, (uint16_t)len,
                                 DEVICE_LOG_WRITE_TIMEOUT_MS);
    }
}

static inline void device_log_u32(uint32_t value)
{
    char text[10];
    uint8_t pos = 0;

    do {
        text[pos++] = (char)('0' + (value % 10U));
        value /= 10U;
    } while ((value != 0U) && (pos < sizeof(text)));

    while (pos > 0U) {
        pos--;
        (void)console_port_write((const uint8_t *)&text[pos], 1U,
                                 DEVICE_LOG_WRITE_TIMEOUT_MS);
    }
}

static inline void device_log_hex_byte(uint8_t value)
{
    static const char hex[] = "0123456789ABCDEF";
    char text[3];

    text[0] = ' ';
    text[1] = hex[value >> 4];
    text[2] = hex[value & 0x0FU];
    (void)console_port_write((const uint8_t *)text, sizeof(text),
                             DEVICE_LOG_WRITE_TIMEOUT_MS);
}

static inline void device_log_bus_bytes(const char *prefix, const uint8_t *data, uint8_t len)
{
    uint8_t i;

    if ((prefix == 0) || (data == 0)) {
        return;
    }

    device_log_write(prefix);

    for (i = 0; i < len; i++) {
        device_log_hex_byte(data[i]);
    }

    device_log_write("\r\n");
}

#endif
