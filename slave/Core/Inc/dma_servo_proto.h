#ifndef DMA_SERVO_PROTO_H
#define DMA_SERVO_PROTO_H

#include <stdint.h>

#define SERVO_MIN_PULSE_US  500U
#define SERVO_MAX_PULSE_US  2500U
#define SERVO_RX_BUF_SIZE   32U

void DmaServoProto_OnIdleFrameIsr(const uint8_t *buf, uint16_t size);
uint8_t DmaServoProto_TryParsePulse(uint16_t *out_pulse_us);

#endif /* DMA_SERVO_PROTO_H */
