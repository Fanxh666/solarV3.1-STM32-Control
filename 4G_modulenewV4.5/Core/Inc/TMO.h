/**
  ******************************************************************************
  * @file    TMO.h
  * @brief This file contains :
  *        Basic IO with DMA
  *        Function that can:
  *           send a message, block till valid response, before timed out.
  ******************************************************************************
  * @attention
  *
  ******************************************************************************
  */

#ifndef TMO_H
#define TMO_H



#include <stdarg.h>

#include "stm32f1xx_hal.h"




#define MO_4G_UART huart2
#define MO_debug_UART huart3
#define MO_485_UART huart1
#define TMO_HTIM htim2



extern TIM_HandleTypeDef TMO_HTIM;

//type of function pointer
typedef uint8_t (*TMO_pResolverTypedef)(const uint8_t* buffer,const uint32_t endIdx);

//method template
#define defMethod(f) uint8_t f (const uint8_t* buffer,const uint32_t len)
//method return values
enum {
 RSV_CONTINUE=0,
 RSV_SUCCESS,
 RSV_ERROR
};

/**
 * Enum var to keep track of the state of TMO state
 */
typedef enum {
 TMO_STATE_Spare,
 TMO_STATE_Busy,
 TMO_STATE_TimedOut,
 TMO_STATE_Success,
 TMO_STATE_UnexpectedResponse
} TMO_state_TypeDef;



inline uint32_t* TMO_getTimer() {
 extern uint32_t TMO_TimerCnt;
 return &TMO_TimerCnt;
}

/**
 * @brief Send a message with uart
 * @return 0 if ok, 1 if not.
 */
uint8_t TMO_send(UART_HandleTypeDef *huart, const uint8_t *MSG, const uint16_t MSG_LEN);

/**
 * DMA being used.
 * @brief Receive a message with uart
 * @return 0 if ok, 1 if not.
 */
uint8_t TMO_recv(UART_HandleTypeDef *huart, uint8_t *buffer, const uint16_t MSG_LEN);


uint8_t TMO_recv_WithResolver(UART_HandleTypeDef *huart, uint8_t *buffer, const uint16_t bufferSize, TMO_pResolverTypedef resolver);


/**
 *
 * @brief Send a message, block till valid response, before timed out.
 * @return 0 if ok, 1 if not.
 * @remark Message validity is checked by pointer resolver
 * @remark The validity of the response is checked by resolver param every ms.\n
 * DMA being used.
 */
uint8_t TMO_send_WithRecv_WithResolver_TimedOut(UART_HandleTypeDef *huart, uint8_t *buffer,
                                                uint32_t bufferSize, TMO_pResolverTypedef resolver,
                                                const uint32_t time_ms, const char *s);
/**
 * The validity of the response is checked by resolver param every ms.\n
 * DMA being used.
 * @brief Send a message, block till valid response, before timed out.
 * @return 0 if ok, 1 if not.
 */
uint8_t TMO_send_WithRecv_WithResolver_TimedOut_v(UART_HandleTypeDef *huart, uint8_t *buffer,
                                                  uint32_t bufferSize, const uint32_t time_ms,
                                                  TMO_pResolverTypedef resolver, const char *s);

/**
 * uses the dma counter to get the position of current received message.
 * @brief get the end of received message
 * @return address of the byte after received message
 */
inline uint8_t *TMO_getReceivedEnd() {
 extern UART_HandleTypeDef * TMO_phuart;
 return TMO_phuart->pRxBuffPtr + (TMO_phuart->RxXferSize -
        __HAL_DMA_GET_COUNTER(TMO_phuart->hdmarx));
}


/**
 * uses the dma counter to get the position of currently received message.
 * @brief get the end of received message
 * @return index of the byte after received message also the length of received message.
 */
inline uint32_t TMO_getReceivedLen() {
 extern UART_HandleTypeDef * TMO_phuart;
 return TMO_phuart->RxXferSize - __HAL_DMA_GET_COUNTER(TMO_phuart->hdmarx);
}



#endif //TMO_H
