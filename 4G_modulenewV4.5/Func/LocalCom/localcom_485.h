//
// Created by 24976 on 2025/2/11.
//

#ifndef localcom_485_H
#define localcom_485_H

#include "global_data.h"






typedef struct
{
    enum
    {//TODO define more codes here
        LC_SubEleProperties=0x1,
        LC_MainEleProperties=0x2,
        LC_ErrorEvents=0x3,
        LC_EtcProperties=0x4,
    }  __attribute__ ((packed)) msgType;

        struct
        {
            uint8_t id;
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
} __attribute__((packed)) LocalCom_Frame_t;


typedef struct
{
    uint8_t id;
    float InputVoltage;
    float OutputVoltage;
    float InputCurrent;
    float OutputCurrent;
    float temperature;
} SubDeviceElectricMessage;

void LocalCom_keepListen();


#endif
