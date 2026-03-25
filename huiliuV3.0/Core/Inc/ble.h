//
// Created by 24976 on 2025/6/20.
//

#ifndef HUILIUV3_BLE_H
#define HUILIUV3_BLE_H


#include "main.h"
#include "com.h"

extern UART_HandleTypeDef huart1;
#define AT_RESP_TIMEOUT  1000  // 指令响应超时
#define BT_RESET_DELAY   500  // 蓝牙复位等待

//命令字节宏定义
#define ConfigureAddress 0x10   //设置适配器地址

typedef enum {
    BT_CONFIG_OK = 0,
    BT_ERR_AT_ENABLE,
    BT_ERR_SPOOF_MODE,
    BT_ERR_NAME_SET,
    BT_ERR_RESET,
    BT_ERR_TIMEOUT
} BT_ConfigStatus;


void BLE_USART1_UART_Init(void);
BT_ConfigStatus Bluetooth_Configure(void);
uint8_t crc8(const uint8_t *data, uint16_t len);
void send_adapter_status(uint8_t id, float in_vol, float in_cur, float out_vol, float out_cur, float temp, uint16_t err);
BT_ConfigStatus Bluetooth_SendAT(const char* cmd,
                                 const char* expected_response,
                                 uint32_t timeout);


#endif //HUILIUV3_BLE_H
