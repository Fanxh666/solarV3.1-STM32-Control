#include "stm32f1xx_hal.h"
#include "tim.h"
#include "usart.h"
#include "TMO.h"
#include "localcom_485.h"

extern LocalCom_Frame_t LC_Buffer;
extern void LC_RxEventCallback(uint16_t size);

uint8_t SendSubDataFlag = 0;

void TMO_TIMCallBack();



void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size) {
    if(huart->Instance == huart1.Instance)
    {
        LC_RxEventCallback(Size);
        HAL_UARTEx_ReceiveToIdle_DMA(&MO_485_UART,(uint8_t *)&LC_Buffer,
        sizeof(LC_Buffer));
    }
}


void HAL_TIM_PeriodElapsedCallback( TIM_HandleTypeDef * htim) {
    if(htim->Instance == htim2.Instance) TMO_TIMCallBack();
    if (htim->Instance == TIM3)
    {
        static uint32_t Timercounter = 0;
        Timercounter++;
        if(Timercounter % 10 == 0) {
            SendSubDataFlag = 1;
        }
        if(Timercounter >= 60) {
            SendSubDataFlag = 2;
            Timercounter = 0;
        }
    }
}
