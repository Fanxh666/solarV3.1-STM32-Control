#ifndef MONGOLIAN_COM_H
#define MONGOLIAN_COM_H


#include "stm32f1xx_hal.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"
#include "main.h"

typedef uint8_t bool;
#define false 0x00u
#define true  (!false)

#define COM_RX_BUFFER_SIZE 128
#define COM_TX_BUFFER_SIZE 128

extern uint8_t g_enable_data_stream;


bool COM_isLock();
void COM_lock();
void COM_unlock();

// RS485方向控制函数
void COM_SetReceiveMode(void);
void COM_SetTransmitMode(void);
void COM_Check485Status(void);
void COM_ShowReceivedData(void);

void COM_clean();
void COM_setup();
HAL_StatusTypeDef COM_printf(const char* format, ...);
void COM_receive();
void COM_waitBusy();

// ================= Debug Print Buffer =================
#define DEBUG_LOG_SIZE 128

typedef struct {
    volatile uint8_t flag;
    char buf[DEBUG_LOG_SIZE];
} DebugLog_t;

void Debug_Log_FromISR(const char *fmt, ...);
void Debug_Process(void);

#endif //MONGOLIAN_COM_H
