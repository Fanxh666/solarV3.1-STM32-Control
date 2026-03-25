//
// Created by 24976 on 2025/2/12.
//

#ifndef HUILIU_485_T_H
#define HUILIU_485_T

#include "main.h"
extern UART_HandleTypeDef huart3;
#define S485_HUART huart3

typedef struct {
    uint8_t type;

        struct
        {
            uint8_t id[6];
            float InputVoltage;
            float OutputVoltage;
            float InputCurrent;
            float OutputCurrent;
            float temperature;
        }__attribute__((packed)) subDeviceElectricMessage;

        struct
        {
            float totalEnergy;
            float currentPower;
        }__attribute__((packed)) mainElectricMessage;

    uint8_t errorCode;
} __attribute__((packed)) S485_Data_t;

void S485_Transmit(const uint8_t * pData,uint16_t len);


#endif //HUILIU_485_T_H
