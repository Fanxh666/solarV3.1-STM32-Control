//
// Created by 24976 on 2025/6/20.
//

#include "ble.h"
#include <stdint.h>
#include <string.h>
#include "PLC_645.h"
#include "eeprom.h"

extern PLC645Handle hPLC645;

void BLE_USART1_UART_Init(void){

    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK)
    {
        Error_Handler();
    }
}

void PLC_USART1_UART_Init(void)
{

    huart1.Instance = USART1;
    huart1.Init.BaudRate = 9600;
    huart1.Init.WordLength = UART_WORDLENGTH_9B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_EVEN;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK)
    {
        Error_Handler();
    }

}


BT_ConfigStatus Bluetooth_SendAT(const char* cmd,
                                 const char* expected_response,
                                 uint32_t timeout){
    uint8_t rx_buf[32] = {0};
    uint8_t rx_len = 0;
    uint32_t start_tick = HAL_GetTick();

    // 1. 发送AT指令（添加回车换行）
    HAL_UART_Transmit(&huart1, (uint8_t*)cmd, strlen(cmd), timeout);

    // 2. 接收响应（带超时检测）
    while ((HAL_GetTick() - start_tick) < timeout) {
        if (HAL_UART_Receive(&huart1, &rx_buf[rx_len], 1, 10) == HAL_OK) {
            // 检测到完整响应（以\n结尾）
            if (rx_buf[rx_len] == '\n') {
                rx_buf[++rx_len] = '\0';  // 添加字符串结束符

                // 3. 验证响应内容
                if (strstr((char*)rx_buf, expected_response) != NULL) {
                    return BT_CONFIG_OK;
                }
                return BT_ERR_TIMEOUT;  // 响应内容不匹配
            }
            rx_len = (rx_len + 1) % 32;  // 防止缓冲区溢出
        }
    }
    return BT_ERR_TIMEOUT;  // 接收超时
}



BT_ConfigStatus Bluetooth_Configure(void){
    BT_ConfigStatus status;

    // 1. 使能蓝牙模块
    status = Bluetooth_SendAT("AT+ENAT\r\n", "OK", AT_RESP_TIMEOUT);
    if (status != BT_CONFIG_OK) return BT_ERR_AT_ENABLE;

    // 2. 设置防伪模式
    status = Bluetooth_SendAT("AT+SPOF\r\n", "OK", AT_RESP_TIMEOUT);
    if (status != BT_CONFIG_OK) return BT_ERR_SPOOF_MODE;

    // 3. 设置设备名称
    status = Bluetooth_SendAT("AT+LENADIEGUANGv1.0\r\n", "OK", AT_RESP_TIMEOUT);
    if (status != BT_CONFIG_OK) return BT_ERR_NAME_SET;

    // 4. 执行模块复位
    status = Bluetooth_SendAT("AT+REST\r\n", "Reset", AT_RESP_TIMEOUT);
    if (status != BT_CONFIG_OK) return BT_ERR_RESET;

    // 5. 等待蓝牙复位完成
    HAL_Delay(BT_RESET_DELAY);
    return BT_CONFIG_OK;
}

uint8_t crc8(const uint8_t *data, uint16_t len) {
    uint8_t crc = 0x00;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x07;
            else
                crc <<= 1;
        }
    }
    return crc;
}

/**
 *蓝牙通讯协议
 *帧头 命令字 长度 数据体 校验和 帧尾
 *0xAA CMD LEN DATA CRC8 0x55
 *
 * */
void send_adapter_status(uint8_t id, float in_vol, float in_cur, float out_vol, float out_cur, float temp, uint16_t err) {
    static uint8_t buf[28];
    buf[0] = 0xAA;
    buf[1] = 0x01;
    buf[2] = 0x17;
    buf[3] = id;

    memcpy(&buf[4],  &in_vol,  4);
    memcpy(&buf[8],  &in_cur,  4);
    memcpy(&buf[12], &out_vol, 4);
    memcpy(&buf[16], &out_cur, 4);
    memcpy(&buf[20], &temp,    4);
    buf[24] = err & 0xFF;         // 错误码低字节
    buf[25] = (err >> 8) & 0xFF;  // 错误码高字节
    buf[26] = crc8(buf, 26);      // 前26字节做CRC8
    buf[27] = 0x55;
    // 发送buf, 长度26
    //HAL_UART_Transmit_DMA(&huart1, buf, 26);
    HAL_UART_Transmit(&huart1, buf, 28,1000);
}

void Configure_Address(void)
{
    Save_Address_Data(hPLC645.rx_buf);
    Updata_PLC_Subnumber();
}

void BLEreso(void)
{
    if (hPLC645.rx_buf[0] == 0xAA)
    {
        switch (hPLC645.rx_buf[1])
        {
            case ConfigureAddress:  // 配置适配器地址
                Configure_Address();
                break;

            default:
                break;
        }
    }
}

/**
 *蓝牙连接状态中断函数
 *连接成功进入蓝牙模式
 *连接断开进入载波通信模式
 * */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if(GPIO_Pin == GPIO_PIN_12)
    {
        if(HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_12) == GPIO_PIN_SET)
        {
            // 蓝牙断开连接
            PLC_USART1_UART_Init();
            HAL_TIM_Base_Start_IT(&PLC_htim);
        }
        else
        {
            // 蓝牙连接成功
            BLE_USART1_UART_Init();
            HAL_TIM_Base_Stop_IT(&PLC_htim);
        }
    }
}
