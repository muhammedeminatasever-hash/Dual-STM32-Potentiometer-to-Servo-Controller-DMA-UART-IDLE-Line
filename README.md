# Dual-STM32 Potentiometer-to-Servo Controller (DMA + UART IDLE-Line)

Distributed two-MCU servo controller using Circular ADC-to-Memory DMA on `STM32F446RE` (Master) and `HAL_UARTEx_ReceiveToIdle_DMA` + `TIM2` PWM on `STM32F072RB` (Slave).

## Hardware & Wiring

| Signal | Master (`STM32F446RE`) | Slave (`STM32F072RB`) | Target / Notes |
| :--- | :--- | :--- | :--- |
| Potentiometer | `PA0` (`ADC1_IN0`) | — | WH148 10 kΩ (`0–3.3V`, Circular DMA2 Stream 0) |
| UART Link | `PA9` (`USART1_TX`) | `PA10` (`USART1_RX`) | `115200 8N1` (`DMA1_Channel3` + IDLE-Line IRQ) |
| Servo PWM | — | `PA0` (`TIM2_CH1`) | `50 Hz` (`PSC=47`, `ARR=19999`, `500–2500 µs`) |
| Ground | `GND` | `GND` | Common ground + external 5V servo supply |

## v2 Critical Fixes Over Initial Draft

- **Master (`master/`):**
  - Eliminated the 1.6 MSPS single-word circular DMA interrupt storm by disabling `DMA_IT_TC | DMA_IT_HT | DMA_IT_TE` and calling `HAL_NVIC_DisableIRQ(DMA2_Stream0_IRQn)` inside `USER CODE BEGIN 2` (survives CubeMX code regeneration).
  - Increased ADC sampling time from `3 cycles` to `ADC_SAMPLETIME_480CYCLES` (`20 µs` at `24 MHz ADCCLK`) for clean settling on a 10 kΩ potentiometer.
  - Replaced `sprintf()` + `HAL_Delay(50)` with bounds-checked `snprintf()`, non-blocking `HAL_GetTick()` 50 ms scheduling, clamped `uint32_t` scaling, and HAL init error checks.
- **Slave (`slave/`):**
  - Fixed missing `TIM2` peripheral clock and pin mux: `MX_TIM2_Init()` now calls `HAL_TIM_Base_Init(&htim2)` (triggering `HAL_TIM_Base_MspInit` → `__HAL_RCC_TIM2_CLK_ENABLE()`) and `HAL_TIM_MspPostInit(&htim2)` (configuring `PA0` as `GPIO_AF2_TIM2`).
  - Extracted `Core/Inc/dma_servo_proto.h` and `Core/Src/dma_servo_proto.c` to move `atoi()` out of `HAL_UARTEx_RxEventCallback` into `main()` using atomic snapshot + strict `strtol()` parsing (`500–2500 µs`).
  - Hardened `HAL_UART_ErrorCallback()` with `HAL_UART_AbortReceive()`, `ORE/NE/FE/PE` flag clearing, and clean DMA re-arming.

## Repository Structure

- `master/` — `STM32F446RE` CubeIDE project (`DMA_MASTER_446RE_POTSERVO.ioc`, `Core/Src/main.c`)
- `slave/` — `STM32F072RB` CubeIDE project (`DMA_SLAVE_072RB_POTSERVO.ioc`, `Core/Src/main.c`, `Core/Src/dma_servo_proto.c`, `Core/Inc/dma_servo_proto.h`)

## Verification Status

- **v2 Build Check:** Full compile & link verified for both MCUs with `arm-none-eabi-gcc` (`-Wall -Wextra -Werror`, 0 warnings):
  - Master (`STM32F446RE`): `text=9964`, `data=92`, `bss=2180`
  - Slave (`STM32F072RB`): `text=9712`, `data=96`, `bss=2224`
- **Hardware Test:** Physical dual-Nucleo hardware test pending.
