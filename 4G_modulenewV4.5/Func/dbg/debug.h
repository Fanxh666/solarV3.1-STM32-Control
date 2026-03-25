//
// Created by diding on 2/19/25.
//

#ifndef DEBUG_H
#define DEBUG_H

//TODO: IN RELEASE VERSIONS, PLEASE CONSIDER REMOVE THE DEBUG__ MARCO BELOW.
#define DEBUG__


#ifdef DEBUG__
#include "stm32f1xx_hal.h"



/**
 * @brief send raw data.
 */
void debug_Report_Raw(const uint8_t *data, uint16_t len);


/**
 * @brief send a C-String.
 */
void debug_Report_String(const char *data);


/**
 * @brief send a log.
 * @param name Subject of log, C-String.
 * @param data Content, C-String.
 */
void debug_Report_Log(const char *name, const char *data);

/**
 * @brief print a divider.
 * @attention param 'name' has to be a C-string.
 */
void debug_Divider(const char *name);




#else

#define debug_Divider(...)
#define debug_Report_String(...)
#define debug_Report_Raw(...)

#endif


#endif //DEBUG_H
