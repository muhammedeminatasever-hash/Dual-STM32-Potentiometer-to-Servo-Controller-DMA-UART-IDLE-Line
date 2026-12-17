#include "dma_servo_proto.h"
#include "stm32f0xx_hal.h"
#include <stdlib.h>
#include <string.h>

static volatile char ready_buf[SERVO_RX_BUF_SIZE];
static volatile uint8_t frame_ready = 0U;

void DmaServoProto_OnIdleFrameIsr(const uint8_t *buf, uint16_t size)
{
    if ((buf == NULL) || (size == 0U))
    {
        return;
    }

    uint16_t copy_len = (size < (uint16_t)SERVO_RX_BUF_SIZE)
                      ? size
                      : (uint16_t)(SERVO_RX_BUF_SIZE - 1U);

    for (uint16_t i = 0U; i < copy_len; i++)
    {
        ready_buf[i] = (char)buf[i];
    }
    ready_buf[copy_len] = '\0';
    frame_ready = 1U;
}

uint8_t DmaServoProto_TryParsePulse(uint16_t *out_pulse_us)
{
    char local_buf[SERVO_RX_BUF_SIZE];

    if ((out_pulse_us == NULL) || (frame_ready == 0U))
    {
        return 0U;
    }

    __disable_irq();
    for (uint8_t i = 0U; i < SERVO_RX_BUF_SIZE; i++)
    {
        local_buf[i] = ready_buf[i];
        if (local_buf[i] == '\0')
        {
            break;
        }
    }
    local_buf[SERVO_RX_BUF_SIZE - 1U] = '\0';
    frame_ready = 0U;
    __enable_irq();

    const char *p = local_buf;
    if (strncmp(p, "PWM:", 4U) == 0)
    {
        p += 4U;
    }

    char *endptr = NULL;
    long val = strtol(p, &endptr, 10);
    if ((endptr == p) || ((*endptr != '\0') && (*endptr != '\r') && (*endptr != '\n')))
    {
        return 0U;
    }

    if ((val < (long)SERVO_MIN_PULSE_US) || (val > (long)SERVO_MAX_PULSE_US))
    {
        return 0U;
    }

    *out_pulse_us = (uint16_t)val;
    return 1U;
}
