#ifndef LOGGER_H
#define LOGGER_H

#include "stm32l4xx_hal.h"

HAL_StatusTypeDef logger_init(ADC_HandleTypeDef *adc, TIM_HandleTypeDef *timer, UART_HandleTypeDef *uart);
void logger_poll(void);

#endif
