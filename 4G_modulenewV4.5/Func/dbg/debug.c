//
// Created by diding on 2/21/25.
//
#include "debug.h"
#include <string.h>
#include "stm32f1xx_hal.h"


extern UART_HandleTypeDef huart3;
#define DEBUG_UART huart3

#ifdef DEBUG__
void debug_Report_Raw(const uint8_t *data, const uint16_t len) {
    while(DEBUG_UART.gState != HAL_UART_STATE_READY) {}
    HAL_UART_Transmit_DMA(&DEBUG_UART, data, len);
}


void debug_Report_String(const char *data) {
    debug_Report_Raw("\r\n", 2);
    debug_Report_Raw((const uint8_t *)data, strlen(data)*sizeof(char));
    debug_Report_Raw("\r\n", 2);
}


void debug_Divider(const char *name) {
    debug_Report_String("\r\n---------------[");
    if(name != NULL) {
        debug_Report_String(name);

    }
    debug_Report_String("]----------------\r\n");
}


void debug_Report_Log(const char *name, const char *data) {
    debug_Report_Raw("\r\n[", 3);
    debug_Report_Raw((const uint8_t *)name, strlen(name)*sizeof(char));
    debug_Report_Raw("]: ", 3);
    debug_Report_Raw((const uint8_t *)data, strlen(data)*sizeof(char));
    debug_Report_Raw("\r\n", 2);
}

#endif