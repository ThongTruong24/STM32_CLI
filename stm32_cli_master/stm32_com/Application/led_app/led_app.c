#include "led_app.h"
#include "message_manager.h"
#include "system_time_port.h"
#include "led_control_msg.h"
#include "led_status_msg.h"
#include "gpio_port.h"

static uint32_t g_led_sequence;
static uint8_t g_blink_enabled;
static uint8_t g_counted_blink;
static uint8_t g_led_state;
static uint16_t g_blink_hz;
static uint16_t g_blink_period_ms;
static uint16_t g_remaining_toggles;
static uint32_t g_last_toggle_ms;

static void publish_led_status(void)
{
    led_status_msg_t status;

    status.led_id = 0;
    status.state = g_led_state;
    status.blinking = g_blink_enabled;
    status.reserved = 0;
    status.hz = g_blink_hz;
    status.remaining_count = (uint16_t)((g_remaining_toggles + 1U) / 2U);

    (void)message_manager_publish(TOPIC_LED_STATUS, &status, sizeof(status));
}

void led_app_init(void)
{
    g_led_sequence = 0;
    g_blink_enabled = 0;
    g_counted_blink = 0;
    g_led_state = LED_STATE_OFF;
    g_blink_hz = 0;
    g_blink_period_ms = 500;
    g_remaining_toggles = 0;
    g_last_toggle_ms = system_time_port_get_ms();
    gpio_port_init();
    publish_led_status();
}

static uint16_t hz_to_toggle_period_ms(uint16_t hz)
{
    uint32_t period_ms;

    if (hz == 0U) {
        return 500U;
    }

    period_ms = 1000UL / ((uint32_t)hz * 2UL);

    if (period_ms == 0UL) {
        period_ms = 1UL;
    }

    if (period_ms > 65535UL) {
        period_ms = 65535UL;
    }

    return (uint16_t)period_ms;
}

void led_app_handle_control(const led_control_msg_t *msg)
{
    if (msg == 0) {
        return;
    }

    switch (msg->command) {
        case LED_CMD_ON:
            g_blink_enabled = 0;
            g_counted_blink = 0;
            g_led_state = LED_STATE_ON;
            g_blink_hz = 0;
            gpio_port_on();
            publish_led_status();
            break;
        case LED_CMD_OFF:
            g_blink_enabled = 0;
            g_counted_blink = 0;
            g_led_state = LED_STATE_OFF;
            g_blink_hz = 0;
            gpio_port_off();
            publish_led_status();
            break;
        case LED_CMD_TOGGLE:
            g_blink_enabled = 0;
            g_counted_blink = 0;
            g_led_state = (g_led_state == LED_STATE_ON) ? LED_STATE_OFF : LED_STATE_ON;
            g_blink_hz = 0;
            gpio_port_toggle();
            publish_led_status();
            break;
        case LED_CMD_BLINK:
            g_blink_enabled = 1;
            g_counted_blink = 0;
            g_blink_hz = 0;
            g_blink_period_ms = (msg->period_ms == 0U) ? 500U : msg->period_ms;
            g_last_toggle_ms = system_time_port_get_ms();
            publish_led_status();
            break;
        case LED_CMD_BLINK_HZ_COUNT:
            g_blink_enabled = 1;
            g_counted_blink = (msg->count == 0U) ? 0U : 1U;
            g_led_state = LED_STATE_OFF;
            g_blink_hz = msg->hz;
            g_blink_period_ms = hz_to_toggle_period_ms(msg->hz);
            g_remaining_toggles = (msg->count > 32767U) ? 65535U : (uint16_t)(msg->count * 2U);
            g_last_toggle_ms = system_time_port_get_ms();
            gpio_port_off();
            publish_led_status();
            break;
        default:
            break;
    }
}

void led_app_update(void)
{
    (void)g_led_sequence;

    if ((g_blink_enabled != 0U) &&
        ((system_time_port_get_ms() - g_last_toggle_ms) >= g_blink_period_ms)) {
        g_last_toggle_ms = system_time_port_get_ms();
        g_led_state = (g_led_state == LED_STATE_ON) ? LED_STATE_OFF : LED_STATE_ON;
        gpio_port_toggle();

        if (g_counted_blink != 0U) {
            if (g_remaining_toggles > 0U) {
                g_remaining_toggles--;
            }

            if (g_remaining_toggles == 0U) {
                g_blink_enabled = 0;
                g_counted_blink = 0;
                g_led_state = LED_STATE_OFF;
                g_blink_hz = 0;
                gpio_port_off();
            }
        }

        publish_led_status();
    }
}
