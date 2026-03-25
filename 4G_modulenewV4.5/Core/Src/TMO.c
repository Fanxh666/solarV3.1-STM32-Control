#include "TMO.h"

#include "debug.h"
#include <string.h>
#include <stdio.h>
//#include "usart.h"






volatile TMO_state_TypeDef TMO_state;


int8_t TMO_recvMsg_TimedOut_Start(UART_HandleTypeDef * huart,
                                  uint8_t *buffer,
                                  uint32_t bufferSize, TMO_pResolverTypedef resolver, uint32_t time_ms);


int8_t TMO_recvMsg_TimedOut_Sync();




// IO BASICS
/**
 * @warning dont use TMO_phuart.
 */
uint8_t TMO_send(UART_HandleTypeDef *huart, const uint8_t *MSG, const uint16_t MSG_LEN){

    if(huart->gState == HAL_UART_STATE_BUSY_TX) {
        return 1;
    }
    HAL_UART_Transmit_DMA(huart,MSG,MSG_LEN);
    return 0;
}

uint8_t TMO_recv(UART_HandleTypeDef *huart, uint8_t *buffer, const uint16_t MSG_LEN) {

    if(huart->gState == HAL_UART_STATE_BUSY_RX) {
        return 1;
    }
    HAL_UART_Receive_DMA(huart,buffer,MSG_LEN);

    return 0;
}

// IO ADVANCE



UART_HandleTypeDef *TMO_phuart;

uint32_t TMO_TimerCnt = 0;

uint8_t TMO_recv_WithResolver(UART_HandleTypeDef *huart, uint8_t *buffer, const uint16_t bufferSize, TMO_pResolverTypedef resolver) {
    if(huart->gState == HAL_UART_STATE_BUSY_RX)
        return 1;
    if(TMO_state == TMO_STATE_Busy) {
        return 2;
    }
    extern TMO_pResolverTypedef TMO_Resolve_Rx;
    if(TMO_recvMsg_TimedOut_Start(huart,buffer,bufferSize,resolver,HAL_MAX_DELAY)) {
        return 1;
    }

    //DO NOTHING HERE

    TMO_recvMsg_TimedOut_Sync();
    return 0;
}




uint8_t TMO_send_WithRecv_WithResolver_TimedOut_v(UART_HandleTypeDef *huart, uint8_t *buffer,
                                                  uint32_t bufferSize, const uint32_t time_ms,
                                                  TMO_pResolverTypedef resolver, const char *s) {

    // 直接使用传入的字符串
    debug_Report_Log("TMO-T", s);  // 修改日志记录原始字符串

    if(TMO_recvMsg_TimedOut_Start(huart,buffer,bufferSize, resolver, time_ms)) {
        return 1;
    }

    // 直接发送原始字符串
    TMO_send(huart, (uint8_t*)s, strlen(s));  // 强制类型转换

    TMO_recvMsg_TimedOut_Sync();

    debug_Report_Raw("\r\n[TMO-R]: ",11);
    debug_Report_Raw(buffer,TMO_getReceivedLen(huart));

    return TMO_state != TMO_STATE_Success;
}

// 删除旧的可变参数版本
uint8_t TMO_send_WithRecv_WithResolver_TimedOut(UART_HandleTypeDef *huart, uint8_t *buffer,
                                                uint32_t bufferSize, TMO_pResolverTypedef resolver,
                                                const uint32_t time_ms, const char *s) {
    // 直接调用v版本函数
    return TMO_send_WithRecv_WithResolver_TimedOut_v(
        huart,
        buffer,
        bufferSize,
        time_ms,
        resolver,
        s
    );
}


volatile uint8_t (*TMO_Resolve_Rx)(const uint8_t* buffer,const uint32_t len);

void TMO_Resolve() {
    if (TMO_Resolve_Rx != NULL) {
        switch(TMO_Resolve_Rx(TMO_phuart->pRxBuffPtr,
                TMO_getReceivedLen(TMO_phuart))) {
            case 0:
                break;
            case 1:
                TMO_state = TMO_STATE_Success;
                break;
            default:
                TMO_state = TMO_STATE_UnexpectedResponse;
        }
    }
};


// HAL CALLBACKS
/**
 *
 * need to be called every ms.
 */
void TMO_TIMCallBack() {
    if(TMO_state == TMO_STATE_Busy) {

        TMO_Resolve();

        if(TMO_TimerCnt != HAL_MAX_DELAY)
        {
            if(TMO_TimerCnt)
                TMO_TimerCnt --;
            else {
                TMO_state = TMO_STATE_TimedOut;
            }
        }
    }
}







int8_t TMO_recvMsg_TimedOut_Start(UART_HandleTypeDef * huart,
                                  uint8_t *buffer,
                                  uint32_t bufferSize, TMO_pResolverTypedef resolver, const uint32_t time_ms) {


    //Function Being Called ever ms, until timed out or get a response.
    extern TMO_pResolverTypedef TMO_Resolve_Rx;


    if(huart->RxState != HAL_UART_STATE_READY) {
        return 1;
    }
    if(TMO_state == TMO_STATE_Busy) {
        return 2;
    }

    memset(buffer,0,bufferSize);

    //config global variables
    TMO_phuart = huart;
    TMO_Resolve_Rx = resolver;
    TMO_TimerCnt = time_ms;

    //start receive with dma
    TMO_recv(TMO_phuart, buffer, bufferSize);

    TMO_state = TMO_STATE_Busy;

    //start timed out
    TMO_HTIM.Instance->CNT = 0;
    HAL_TIM_Base_Start_IT(&TMO_HTIM);
    return 0;
}


int8_t TMO_recvMsg_TimedOut_Sync() {
    while(TMO_state == TMO_STATE_Busy) {}

    HAL_TIM_Base_Stop_IT(&TMO_HTIM);
    HAL_UART_DMAStop(TMO_phuart);

    return 0;
}