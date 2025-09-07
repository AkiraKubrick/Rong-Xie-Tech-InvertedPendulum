//
// Created by FilmFanatical on 25-8-2.
//
#include "RP.h"
#include "adc.h"



void RP_Init(void) {
    HAL_ADCEx_Calibration_Start(&hadc2);
}

uint16_t RP_GetValue(uint32_t n) {
    static ADC_ChannelConfTypeDef sConfig ;
    sConfig.Rank = 1; // 非扫描模式下 Rank 填 1
    sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;

    // 设置目标通道
    switch (n) {
        case 1:
            sConfig.Channel = ADC_CHANNEL_2;
            break;
        case 2:
            sConfig.Channel = ADC_CHANNEL_3;
            break;
        case 3:
            sConfig.Channel = ADC_CHANNEL_4;
            break;
        case 4:
            sConfig.Channel = ADC_CHANNEL_5;
            break;
        default:
            break;
    }
    HAL_ADC_ConfigChannel(&hadc2, &sConfig);

    HAL_ADC_Start(&hadc2);
    HAL_ADC_PollForConversion(&hadc2, HAL_MAX_DELAY);

    return HAL_ADC_GetValue(&hadc2);
}