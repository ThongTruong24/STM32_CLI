#include "led_blink.h"
#include "main.h"
#include "msgbus.h"
#include "led_control_msg.h"
#include "led_status_msg.h"
#include "drv_led.h"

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

    (void)msgbus_publish(TOPIC_LED_STATUS, &status, sizeof(status));
}

void led_blink_init(void)
{
    g_led_sequence = 0;
    g_blink_enabled = 0;
    g_counted_blink = 0;
    g_led_state = LED_STATE_OFF;
    g_blink_hz = 0;
    g_blink_period_ms = 500;
    g_remaining_toggles = 0;
    g_last_toggle_ms = HAL_GetTick();
    drv_led_init();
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

void led_blink_update(void)
{
    led_control_msg_t msg;

    if (msgbus_copy(TOPIC_LED_CONTROL, &msg, sizeof(msg), &g_led_sequence) != 0U) {
        switch (msg.command) {
        case LED_CMD_ON:
            g_blink_enabled = 0;
            g_counted_blink = 0;
            g_led_state = LED_STATE_ON;
            g_blink_hz = 0;
            drv_led_on();
            publish_led_status();
            break;
        case LED_CMD_OFF:
            g_blink_enabled = 0;
            g_counted_blink = 0;
            g_led_state = LED_STATE_OFF;
            g_blink_hz = 0;
            drv_led_off();
            publish_led_status();
            break;
        case LED_CMD_TOGGLE:
            g_blink_enabled = 0;
            g_counted_blink = 0;
            g_led_state = (g_led_state == LED_STATE_ON) ? LED_STATE_OFF : LED_STATE_ON;
            g_blink_hz = 0;
            drv_led_toggle();
            publish_led_status();
            break;
        case LED_CMD_BLINK:
            g_blink_enabled = 1;
            g_counted_blink = 0;
            g_blink_hz = 0;
            g_blink_period_ms = (msg.period_ms == 0U) ? 500U : msg.period_ms;
            g_last_toggle_ms = HAL_GetTick();
            publish_led_status();
            break;
        case LED_CMD_BLINK_HZ_COUNT:
            g_blink_enabled = 1;
            g_counted_blink = (msg.count == 0U) ? 0U : 1U;
            g_led_state = LED_STATE_OFF;
            g_blink_hz = msg.hz;
            g_blink_period_ms = hz_to_toggle_period_ms(msg.hz);
            g_remaining_toggles = (msg.count > 32767U) ? 65535U : (uint16_t)(msg.count * 2U);
            g_last_toggle_ms = HAL_GetTick();
            drv_led_off();
            publish_led_status();
            break;
        default:
            break;
        }
    }

    if ((g_blink_enabled != 0U) && ((HAL_GetTick() - g_last_toggle_ms) >= g_blink_period_ms)) {
        g_last_toggle_ms = HAL_GetTick();
        g_led_state = (g_led_state == LED_STATE_ON) ? LED_STATE_OFF : LED_STATE_ON;
        drv_led_toggle();

        if (g_counted_blink != 0U) {
            if (g_remaining_toggles > 0U) {
                g_remaining_toggles--;
            }

            if (g_remaining_toggles == 0U) {
                g_blink_enabled = 0;
                g_counted_blink = 0;
                g_led_state = LED_STATE_OFF;
                g_blink_hz = 0;
                drv_led_off();
            }
        }

        publish_led_status();
    }
}
