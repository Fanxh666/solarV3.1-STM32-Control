#include "localcom_485.h"
#include "TMO.h"
#include "debug.h"

uint8_t LC_isReceived;
LocalCom_Frame_t LC_Buffer;
SubDeviceElectricMessage SubDeviceData[8];

extern UART_HandleTypeDef MO_485_UART;
void LocalCom_keepListen() {

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11,GPIO_PIN_RESET);
    LC_isReceived = 0;

    //TODO HOW TO GET CORRECT STATE?
    if(MO_485_UART.RxState != HAL_UART_STATE_BUSY_RX) {
        if(HAL_UARTEx_ReceiveToIdle_DMA(&MO_485_UART,(uint8_t *)&LC_Buffer,
        sizeof(LC_Buffer)) != HAL_OK) {
            debug_Report_Log("ERROR","Reception_Error");
        }
        else {
        }
    }
}

void LC_RxEventCallback(uint16_t size) {
    LC_isReceived = 1;

    switch (LC_Buffer.msgType) {

    case LC_SubEleProperties:
        SubDeviceData[LC_Buffer.subDeviceElectricMessage.id - 1].id = LC_Buffer.subDeviceElectricMessage.id;
        SubDeviceData[LC_Buffer.subDeviceElectricMessage.id - 1].InputVoltage = LC_Buffer.subDeviceElectricMessage.InputVoltage;
        SubDeviceData[LC_Buffer.subDeviceElectricMessage.id - 1].OutputVoltage = LC_Buffer.subDeviceElectricMessage.OutputVoltage;
        SubDeviceData[LC_Buffer.subDeviceElectricMessage.id - 1].InputCurrent = LC_Buffer.subDeviceElectricMessage.InputCurrent;
        SubDeviceData[LC_Buffer.subDeviceElectricMessage.id - 1].OutputCurrent = LC_Buffer.subDeviceElectricMessage.OutputCurrent;
        SubDeviceData[LC_Buffer.subDeviceElectricMessage.id - 1].temperature = LC_Buffer.subDeviceElectricMessage.temperature;
        break;

    case LC_MainEleProperties:

        break;

    case LC_ErrorEvents:

        // TODO
        break;

    default:
        break;
    }

}

