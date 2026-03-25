#ifndef MONGOLIAN_COM_H
#define MONGOLIAN_COM_H


#include "stm32f1xx_hal.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"

typedef uint8_t bool;
#define false 0x00u
#define true  (!false)

#define COM_RX_BUFFER_SIZE 128
#define COM_TX_BUFFER_SIZE 128

bool COM_isLock();
void COM_lock();
void COM_unlock();

void COM_clean();
void COM_setup();
HAL_StatusTypeDef COM_printf(const char* format, ...);
void COM_receive();
void COM_waitBusy();

#endif //MONGOLIAN_COM_H
