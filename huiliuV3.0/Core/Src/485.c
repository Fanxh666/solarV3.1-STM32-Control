//
// Created by 24976 on 2025/2/12.
//
#include "485.h"


void S485_Transmit(const uint8_t * pData,uint16_t len)
{
    HAL_GPIO_WritePin(RW3_GPIO_Port,RW3_Pin,GPIO_PIN_SET);
    HAL_UART_Transmit(&S485_HUART,
                        pData,    // 数据指针
                        len,     // 数据长度
                        HAL_MAX_DELAY);
    HAL_GPIO_WritePin(RW3_GPIO_Port,RW3_Pin,GPIO_PIN_RESET);
}