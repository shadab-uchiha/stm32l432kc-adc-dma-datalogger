#include "logger.h"
#include <stdio.h>

#define CHANNELS 2U
#define SCANS 32U
#define HALF_SIZE (CHANNELS * SCANS)

typedef struct {
    uint16_t min;
    uint16_t max;
    uint16_t average;
} Stats;

static ADC_HandleTypeDef *adc1;
static UART_HandleTypeDef *uart2;
static uint16_t samples[2 * HALF_SIZE];
static volatile Stats result[CHANNELS];
static volatile uint8_t ready;
static volatile uint32_t dropped;
static volatile uint32_t block;

static void process_block(uint16_t *data)
{
    for (uint32_t ch = 0; ch < CHANNELS; ch++) {
        uint32_t sum = 0;
        uint16_t min = 4095, max = 0;

        for (uint32_t i = 0; i < SCANS; i++) {
            uint16_t value = data[i * CHANNELS + ch];
            sum += value;
            if (value < min) min = value;
            if (value > max) max = value;
        }

        result[ch].min = min;
        result[ch].max = max;
        result[ch].average = sum / SCANS;
    }

    if (ready) dropped++;
    block++;
    ready = 1;
}

HAL_StatusTypeDef logger_init(ADC_HandleTypeDef *adc, TIM_HandleTypeDef *timer, UART_HandleTypeDef *uart)
{
    adc1 = adc;
    uart2 = uart;
    ready = 0;
    block = 0;
    dropped = 0;

    if (HAL_ADCEx_Calibration_Start(adc, ADC_SINGLE_ENDED) != HAL_OK)
        return HAL_ERROR;

    if (HAL_ADC_Start_DMA(adc, (uint32_t *)samples, 2 * HALF_SIZE) != HAL_OK)
        return HAL_ERROR;

    if (HAL_TIM_Base_Start(timer) != HAL_OK) {
        HAL_ADC_Stop_DMA(adc);
        return HAL_ERROR;
    }

    return HAL_OK;
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *adc)
{
    if (adc == adc1)
        process_block(samples);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *adc)
{
    if (adc == adc1)
        process_block(samples + HALF_SIZE);
}

void logger_poll(void)
{
    Stats data[CHANNELS];
    uint32_t id, lost;
    char line[100];

    uint32_t irq = __get_PRIMASK();
    __disable_irq();

    if (!ready) {
        __set_PRIMASK(irq);
        return;
    }

    for (uint32_t ch = 0; ch < CHANNELS; ch++) {
        data[ch].min = result[ch].min;
        data[ch].max = result[ch].max;
        data[ch].average = result[ch].average;
    }

    id = block;
    lost = dropped;
    ready = 0;
    __set_PRIMASK(irq);

    for (uint32_t ch = 0; ch < CHANNELS; ch++) {
        uint32_t mv = (uint32_t)data[ch].average * 3300 / 4095;
        int n = snprintf(line, sizeof(line), "%lu,%lu,%u,%u,%u,%lu,%lu\r\n",
                         (unsigned long)id, (unsigned long)ch,
                         (unsigned)data[ch].min, (unsigned)data[ch].max,
                         (unsigned)data[ch].average, (unsigned long)mv,
                         (unsigned long)lost);
        if (n > 0 && n < (int)sizeof(line))
            HAL_UART_Transmit(uart2, (uint8_t *)line, (uint16_t)n, 100);
    }
}
