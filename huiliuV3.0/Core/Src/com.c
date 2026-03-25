

#include "com.h"



/*======module: Command UART======*/

extern UART_HandleTypeDef huart1;

static volatile bool com_lock = false;
static uint8_t com_rxBuffer[COM_RX_BUFFER_SIZE];
static uint8_t com_aRxBuffer;
static uint16_t com_rxCnt = 0;

void COM_clean(){
  memset(com_rxBuffer, 0x00, sizeof(com_rxBuffer));
  com_rxCnt = 0;
}

void COM_setup(){
  COM_clean();
  HAL_UART_Receive_IT(&huart1, &com_aRxBuffer, 1);
}

HAL_StatusTypeDef COM_printf(const char* format, ...){
  va_list args;
  uint32_t length;
  uint8_t buff[COM_TX_BUFFER_SIZE];
  va_start(args,format);
  length = vsnprintf((char*)buff, COM_TX_BUFFER_SIZE, (char*)format, args);
  va_end(args);
  HAL_StatusTypeDef res = HAL_UART_Transmit(&huart1,buff,length,1000);
  return res;
}

void COM_waitBusy(){
  while(HAL_UART_GetState(&huart1)==HAL_BUSY);
}

void COM_receive(){
  if(com_lock) return;
  if(com_rxCnt >= COM_RX_BUFFER_SIZE){
    COM_clean();
    HAL_UART_Receive_IT(&huart1, &com_aRxBuffer, 1);
  }
  com_rxBuffer[com_rxCnt++] = com_aRxBuffer;
  if(com_rxBuffer[com_rxCnt - 2] == '\r' && com_rxBuffer[com_rxCnt - 1] == '\n'){
    COM_printf("%s",com_rxBuffer);
    COM_clean();
  }
  HAL_UART_Receive_IT(&huart1, &com_aRxBuffer, 1);
}
