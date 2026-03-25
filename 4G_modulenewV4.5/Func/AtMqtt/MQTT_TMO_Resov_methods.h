/**
 * Methods that used by resolver to
 * detect whether the reception is
 * Completed or not.
 *
 * They are called by pointer only.
 */




#ifndef MQTT_RESOV_METHODS_H
#define MQTT_RESOV_METHODS_H

#include "debug.h"
#include "TMO.h"
#include "MQTT_Marcos.h"


/**
 * INLINE\n
 * @brief Compare two different memories.
 * @param len length
 * @param mem1 memory 1
 * @param mem2 memory 2
 * @return if same: 0, if different: 1.
 *
 */
inline int8_t memCmp(const uint8_t len, const uint8_t * mem1, const uint8_t * mem2) {
    for(int i = 0; i < len; i++) {
        if(mem1[i] != mem2[i]) {
            return 1;
        }
    }
    return 0;
}



// barely small enough to make it inline.
inline int8_t memCmp_wildCard(const uint8_t len, const uint8_t * mem1, const uint8_t * mem2) {
    for(int i = 0; i < len; i++) {
        if(mem1[i] != mem2[i] && mem2[i] != '?') {
            return 1;
        }
    }
    return 0;
}





//judge if the end of message matches the const string,
//whose length is predetermined by size of, so that it
//take less time to resovle.
#define mem_END_CMP(x) memCmp((sizeof(x) +3), TMO_getReceivedEnd() - (sizeof(x) +3), (const uint8_t *)RN_Brace(x))




//they could be placed elsewhere in a *.c file.

defMethod(TMO_resolve_CPIN) {
    if(len < 12)
        return RSV_CONTINUE;
    if(memCmp(12,buffer,RN_Brace("+CPIN: READY"))==0)
        return RSV_SUCCESS;
        return RSV_ERROR;
}

defMethod(TMO_resolve_OkAtEnd)
{
    if(len < 6)
        return RSV_CONTINUE;
    if(mem_END_CMP("OK") == 0)
        return RSV_SUCCESS;
    if(mem_END_CMP("ERROR") == 0)
        return RSV_ERROR;
    return RSV_CONTINUE;
}

defMethod(TMO_resolve_OpenCmdResponse)
{
    if(len < 5)
        return RSV_CONTINUE;
    if(mem_END_CMP("+QMTOPEN: 0,0") == 0)
        return RSV_SUCCESS;
    if(mem_END_CMP("+QMTOPEN: 0,2") == 0)
        return RSV_SUCCESS;         //cline is already set up.
    // todo : resolve other error code OF AT+OPEN
    return RSV_CONTINUE;
}

defMethod(TMO_resolve_OkAtBgn)
{
    if(len < 5)
        return RSV_CONTINUE;
    if(memCmp(6,buffer,RN_Brace("OK")) == 0)
        return RSV_SUCCESS;
    if (memCmp(9,buffer,RN_Brace("ERROR")) == 0 )
        return RSV_ERROR;
    return RSV_CONTINUE;
}

defMethod(TMO_resolve_RdyResponse)
{
    if(memCmp(7,buffer,RN_Brace("RDY")) == 0)
        return RSV_SUCCESS;
    return RSV_CONTINUE;
}


defMethod(TMO_resolve_PubexCmdResponse)
{
    if(len < 5)
        return RSV_CONTINUE;
    if(memCmp(6,buffer,RN_Brace("OK")) == 0) {
        if(memCmp_wildCard(sizeof("+QMTPUBEX: ?,?,?")-1,buffer+6+2,"+QMTPUBEX: ?,?,?") == 0)
            return RSV_SUCCESS;
    }
    else if (memCmp(9,buffer,RN_Brace("ERROR")) == 0 ) {
        return RSV_ERROR;
    }
    return RSV_CONTINUE;
}



//
// uint8_t * _RSOV_CMH;
// uint16_t _RSOV_size;
// #define TMO_resolve_OkAtBgnWith(a) _RSOV_CMH = a, _RSOV_size = strlen(a)
// defMethod(TMO_Resolve_BGN_OK_with)
// {
//     if(memCmp(6,buffer,RN_Brace("OK")) == 0) {
//         if(memCmp(_RSOV_size,buffer+6+2,_RSOV_CMH) == 0)
//             return 1;
//     }
//     else if (  memCmp(9,buffer,RN_Brace("ERROR")) == 0 ) {
//         return 2;
//     }
//     return 0;
// }

defMethod(TMO_resolve_RightArrow)
{
    if(memCmp(5,buffer,"\r\n> ") == 0) {
        return RSV_SUCCESS;
    }
    else if (  memCmp(9,buffer,RN_Brace("ERROR")) == 0 ) {
        return RSV_ERROR;
    }
    return RSV_CONTINUE;
}
extern uint8_t MQTTResponse_buffer[1024];
defMethod(TMO_resolve_QMTRECV_NTP)
{
    if(len<5)
        return RSV_CONTINUE;
    if(strstr((const char*)buffer, "OK") != NULL)
    {
        const char* resp_start = strstr((const char*)buffer, "response\",");
        if (resp_start) {
            if(len<132)
                return RSV_CONTINUE;
            // 跳过 "response\"," 的 10 个字符（包含逗号）
            const char* num_start = resp_start + 10;
            char* end_ptr;

            // 转换数字并获取结束位置
            long value = strtoul(num_start, &end_ptr, 10);

            // 找到数字后的逗号
            const char* data_start = strchr(end_ptr, ',');
            if(data_start && value > 0) {
                data_start+=2; // 跳过逗号和引号

                // 计算实际可拷贝长度
                size_t copy_len = value;
                const char* buffer_end = (const char*)buffer + len;
                if(data_start + copy_len > buffer_end) {
                    copy_len = buffer_end - data_start;
                }

                // 执行内存拷贝
                memset(MQTTResponse_buffer, 0, 1024);
                memcpy(MQTTResponse_buffer, data_start, copy_len);
                MQTTResponse_buffer[copy_len] = '\0'; // 添加终止符
                return RSV_SUCCESS;
            }
        }
        else
        {
            return RSV_CONTINUE;
        }
    }
    else if (  memCmp(9,buffer,RN_Brace("ERROR")) == 0 )
    {
        return RSV_ERROR;
    }
    return RSV_CONTINUE;
}

#endif
