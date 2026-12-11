# STM32 ADC + DMA Datalogger

NUCLEO-L432KC | STM32 HAL | ADC1, DMA, TIM2 and USART2

The ADC samples two analog inputs at 100 Hz per channel. Circular DMA fills a
buffer while the CPU handles other work. Each 32-scan block is reduced to
minimum, maximum and average, then sent as CSV through the ST-LINK virtual COM
port. Save the terminal output to a CSV file if needed.

## Wiring

| Input | Nucleo pin |
|---|---|
| ADC channel 1 | A0 / PA0 |
| ADC channel 2 | A1 / PA1 |
| USB | ST-LINK connector |

For a basic test, connect A0 to GND and A1 to 3V3 with jumpers. Disconnect before
changing wires. Never apply 5 V to an ADC pin. Use a 3.3 V potentiometer or
compatible analog sensor for variable readings.

## STM32CubeIDE setup

Create a project for NUCLEO-L432KC using HAL. Use the following settings:

| Peripheral | Configuration |
|---|---|
| Clock | HSI16, SYSCLK 16 MHz, APB1 undivided |
| TIM2 | Internal clock, prescaler 15999, counter period 9, TRGO update |
| ADC1 | 12-bit, right aligned, scan enabled, 2 conversions |
| Ranks | IN5 (PA0), IN6 (PA1), 47.5 or longer sampling cycles |
| ADC trigger | TIM2 TRGO, rising edge; continuous conversion disabled |
| ADC DMA | Continuous requests enabled; circular; peripheral and memory halfword; memory increment |
| NVIC | Enable ADC DMA channel IRQ; CubeMX selects the valid DMA request |
| USART2 | 115200, 8N1; PA2 TX and PA15 RX for onboard VCP |

Keep ADC clock within device limits. Initialize DMA before ADC1. Copy logger.c
into Core/Src and logger.h into Core/Inc. In generated main.c, include logger.h
and call after peripheral initialization:

```c
if (logger_init(&hadc1, &htim2, &huart2) != HAL_OK)
    Error_Handler();
```

In the while loop:

```c
logger_poll();
```

Open PuTTY or a serial monitor at 115200 baud. Column order:

```text
block,channel,min,max,average,millivolts,dropped
```

With A0 at ground and A1 at 3V3, the first channel should read near zero and the
second near 4095. Millivolts are estimated using nominal 3.3 V.

## Status

Fresh HAL application for the L432KC. The CubeIDE integration, flash and hardware
results are not yet verified. No hardware measurements are claimed.

Idea reference: [MindModules ADC + DMA Datalogger](https://github.com/themindmodules/mindmodules-demo-projects/tree/main/01-stm32-adc-dma-datalogger).
Independent implementation; no reference source files redistributed.
