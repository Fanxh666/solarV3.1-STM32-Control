//
// Created by diding on 2/9/25.
//

#include <string.h>
#include "stm32f1xx_hal.h"
#include "TMO.h"
// MQTT UTILITIES

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>

#include "MQTT.h"
#include "MQTT_Marcos.h"
#include "MQTT_TMO_Resov_methods.h"

#include "global_data.h"
#include "debug.h"
#include "cJSON.h"


#define M4G_RxBufferSize 1024

#define MAX_BUFFER_SIZE 128
#define Cjson_local_buffer_size 1024
uint8_t M4G_RxBuffer[M4G_RxBufferSize];
uint8_t MQTTResponse_buffer[1024];
extern UART_HandleTypeDef MO_4G_UART;

uint8_t MQTT_UTILITY_CfgRecvMode();
void Cjson_ResloverNTR(char *buffer);
uint8_t MQTT_CLIENT_pubforNTP(const uint8_t qos, const char * topic,const char *msg);
/**
 * @brief This function will send the load with
 * @param qos Quality of Service
 * @param topic Topic to publish to
 * @param msg a string, Usually QMT_MSS_XXX.
 * @param ... variables to replace the placeholders in msg string
 */
uint8_t MQTT_CLIENT_pubEX(const uint8_t qos, const char * topic,const char *msg);


extern volatile TMO_state_TypeDef TMO_state;



// 修改原 stringbuff 的声明（约在文件第40行）
uint8_t MQTT_setUp(){
    MQTT_UTILITY_AT_Diagnose();
    MQTT_UTILITY_CfgRecvMode();
    debug_Report_String("[4G]: DISABLE command echo...");
    char stringbuff[MAX_BUFFER_SIZE];  // 改为本地字符数组
    strncpy(stringbuff, "ATE0\r", MAX_BUFFER_SIZE);

    TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,M4G_RxBuffer,M4G_RxBufferSize, TMO_resolve_OkAtBgn,
        1*1000, stringbuff);
    if(TMO_state!=TMO_STATE_Success) {
        return 1;
    }

    debug_Report_String("[4G]: CHECK SIGNAL");
    memset(stringbuff,0,MAX_BUFFER_SIZE);
    strncpy(stringbuff, ATp("CSQ"), MAX_BUFFER_SIZE);
    TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,M4G_RxBuffer, M4G_RxBufferSize, TMO_resolve_OkAtEnd,
        1*1000,stringbuff);
    if(TMO_state!=TMO_STATE_Success) {
        return 2;
    }

    debug_Report_String("[4G]: CHECK CPIN");
    memset(stringbuff,0,MAX_BUFFER_SIZE);
    strncpy(stringbuff, ATp("CPIN?"), MAX_BUFFER_SIZE);
    TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,M4G_RxBuffer, M4G_RxBufferSize, TMO_resolve_CPIN,
        1*1000,stringbuff);
    if(TMO_state == TMO_STATE_UnexpectedResponse) {
        debug_Report_String("[DEBUG]: SIM ERROR: Invalid Sim or sim is locked");
        return 3;
    }

    return 0;

}


uint8_t MQTT_CLIENT_setUp(){

    HAL_Delay(700);
    debug_Report_String("[Client]: OPEN network...");

    TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,M4G_RxBuffer, M4G_RxBufferSize,
        TMO_resolve_OpenCmdResponse, 120*1000, ATp(MQTTOPEN));
    if(TMO_state!=TMO_STATE_Success) {
        debug_Report_Log("Client","fail to open");
        return 1;
    }
    TMO_state=TMO_STATE_Spare;

    HAL_Delay(70);
    debug_Report_String("[Client]: LOGGING to the server...");

    HAL_Delay(70);
    TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,M4G_RxBuffer, M4G_RxBufferSize,
        TMO_resolve_OkAtBgn, 5*1000, ATp(MQTTCONN));
    // if(TMO_state!=TMO_STATE_Success) {
    //     debug_Report_Log("Client","fail to login");
    //     return 2;
    // }TODO　error handling
    TMO_state=TMO_STATE_Spare;

    HAL_Delay(700);
    return 0;
}


uint8_t MQTT_CLIENT_sendOnlineMsg(Global_data_t *global_data){
    // 获取当前时间戳
    MQTT_UTILITY_getTime(global_data);

    // 记录日志，表示正在更新在线状态
    debug_Report_Log("CLIENT","Update online status");

    // 生成包含时间戳的JSON字符串
    char* json_str = QMT_MSG_Online_cJSON(global_data->timestamp);

    // 定义本地字符数组，用于存储JSON字符串
    char stringbuff[Cjson_local_buffer_size];

    // 将JSON字符串复制到本地数组中
    strncpy(stringbuff, json_str, Cjson_local_buffer_size);

    // 释放动态分配的JSON字符串内存
    free(json_str);

    // 发布JSON数据到MQTT主题
    return MQTT_CLIENT_pubEX(1,QMT_TOPIC_Online,stringbuff);
}

uint8_t MQTT_CLIENT_sendOTA_Version(Global_data_t *global_data){
    // 获取当前时间戳
    MQTT_UTILITY_getTime(global_data);

    // 记录日志，表示正在更新在线状态
    debug_Report_Log("CLIENT","Update OTA_Version");

    cJSON* root = cJSON_CreateObject();
    char messageIdbuff[128];
    snprintf(messageIdbuff, 128, "%s%s", MAIN_DEVICE_ID, global_data->timestamp);
    cJSON_AddStringToObject(root, "messageId", messageIdbuff);
    cJSON_AddStringToObject(root, "deviceId", MAIN_DEVICE_ID);
    cJSON_AddStringToObject(root, "timestamp", global_data->timestamp);
    cJSON* json_arry = cJSON_CreateArray();
    cJSON* json_firmware = cJSON_CreateObject();
    cJSON_AddNumberToObject(json_firmware,"type", 0);
    cJSON_AddStringToObject(json_firmware, "name", SoftName);
    cJSON_AddStringToObject(json_firmware, "version", SoftwareVersion);
    cJSON_AddItemToArray(json_arry, json_firmware);
    cJSON_AddItemToObject(root, "info", json_arry);
    char* json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    char stringbuff[Cjson_local_buffer_size];
    strncpy(stringbuff, json_str, Cjson_local_buffer_size);
    free(json_str);
    return MQTT_CLIENT_pubEX(1,QMT_TOPIC_OTA_VERSION,stringbuff);
}

uint8_t MQTT_CLIENT_sendData_MainDeviceSim(Global_data_t *global_data) {
    MQTT_UTILITY_getTime(global_data);

    debug_Report_Log("CLIENT","pub sim info");
    // 调用 QMT_PROPERTIES_MainInfo_SIM_cJSON 生成 JSON 字符串
    char* sim_json_str = QMT_PROPERTIES_MainInfo_SIM_cJSON(global_data->sim_card.IMSI,
                                                           global_data->sim_card.ICCID,
                                                           global_data->sim_card.MSISDN);
    // 调用 QMT_MSG_Main_cJSON 生成最终的 JSON 字符串
    char* json_str = QMT_MSG_Main_cJSON(global_data->timestamp, sim_json_str);
    // 释放 sim_json_str 占用的内存
    free(sim_json_str);

    char stringbuff[Cjson_local_buffer_size];
    strncpy(stringbuff, json_str, Cjson_local_buffer_size);
    // 释放 json_str 占用的内存
    free(json_str);
    return MQTT_CLIENT_pubEX(0,QMT_TOPIC_Properties,stringbuff);
}

uint8_t MQTT_CLIENT_sendData_MainDeviceElectric(Global_data_t *global_data, LocalCom_Frame_t *message) {
    MQTT_UTILITY_getTime(global_data);

    debug_Report_Log("CLIENT","Send data of Overall statistics");
    char* MainElectric_json_str = QMT_PROPERTIES_MainElectric_cJSON(
        message->mainElectricMessage.currentPower,
        message->mainElectricMessage.totalEnergy,
        message->subDeviceElectricMessage.temperature
    );
    char* json_str = QMT_MSG_Main_cJSON(global_data->timestamp, MainElectric_json_str);
    free(MainElectric_json_str);
    char stringbuff[Cjson_local_buffer_size];
    strncpy(stringbuff, json_str, Cjson_local_buffer_size);
    free(json_str);
    return MQTT_CLIENT_pubEX(0,QMT_TOPIC_Properties,stringbuff);
}

uint8_t MQTT_CLIENT_sendData_CurrentlyStoredSubDevice(Global_data_t *global_data, SubDeviceElectricMessage *message) {

    if(message->id == 0) {
        return 1;
    }
    MQTT_UTILITY_getTime(global_data);


    debug_Report_Log("CLIENT","Send data of currently gotten sub device");
    char* subDeviceElectric_json_str = QMT_PROPERTIES_SubDeviceElectric_cJSON(
        message->id,
        message->InputVoltage,
        message->OutputVoltage,
        message->InputCurrent,
        message->OutputCurrent,
        message->temperature
    );
    char* json_str = QMT_MSG_SubDevice_cJSON(global_data->timestamp,
                                             message->id,
                                             subDeviceElectric_json_str);
    free(subDeviceElectric_json_str);
    char stringbuff[Cjson_local_buffer_size];
    strncpy(stringbuff, json_str, Cjson_local_buffer_size);
    free(json_str);
    return MQTT_CLIENT_pubEX(0,QMT_TOPIC_Properties,stringbuff);
}

uint8_t MQTT_CLIENT_sendData_MainDeviceProducer(Global_data_t *global_data) {
    MQTT_UTILITY_getTime(global_data);

    debug_Report_Log("CLIENT","Send data of currently gotten sub device");
    char* MainInfoProducer_json_str = QMT_PROPERTIES_MainInfo_Producer_cJSON();
    char* json_str = QMT_MSG_Main_cJSON(global_data->timestamp, MainInfoProducer_json_str);
    free(MainInfoProducer_json_str);
    char stringbuff[Cjson_local_buffer_size];
    strncpy(stringbuff, json_str, Cjson_local_buffer_size);
    free(json_str);
    return MQTT_CLIENT_pubEX(0,QMT_TOPIC_Properties,stringbuff);
}

uint8_t MQTT_CLIENT_sendData_ErrorEvents(Global_data_t *global_data, LocalCom_Frame_t *message) {
    MQTT_UTILITY_getTime(global_data);
    if(message->msgType != LC_SubEleProperties) {
        debug_Report_Log("CLIENT","Corrupted Data");
    }
    debug_Report_Log("CLIENT","ErrorEvents");

    char* Event_json_str = NULL;  // 仅定义一次

    switch (message->errorCode)
    {
        case FAULT_OV_TEMP:
            Event_json_str = QMT_PROPERTIES_ErrorEvents_cJSON(message->subDeviceElectricMessage.id,OV_TemperatureId, global_data->timestamp, 0);
            break;
        case FAULT_LOW_VOLTAGE:
            Event_json_str = QMT_PROPERTIES_ErrorEvents_cJSON(message->subDeviceElectricMessage.id,LOW_VOLTAGEId, global_data->timestamp, 0);
            break;
        case FAULT_OV_INPUT_VOLTAGE:
            Event_json_str = QMT_PROPERTIES_ErrorEvents_cJSON(message->subDeviceElectricMessage.id,OV_INUPTVOLTAGEId, global_data->timestamp, 0);
            break;
        case FAULT_OV_OUTPUT_VOLTAGE:
            Event_json_str = QMT_PROPERTIES_ErrorEvents_cJSON(message->subDeviceElectricMessage.id,OV_OUTUPTVOLTAGEId, global_data->timestamp, 1);
            break;
        case FAULT_OV_INPUT_CURRENT:
            Event_json_str = QMT_PROPERTIES_ErrorEvents_cJSON(message->subDeviceElectricMessage.id,OV_INCURRENTId, global_data->timestamp, 1);
            break;
        default:
            return 0;
    }

    if (Event_json_str != NULL) {
        char* json_str = QMT_MSG_SubEvent_cJSON(global_data->timestamp, message->subDeviceElectricMessage.id, Event_json_str);
        if (json_str != NULL) {
            uint8_t result = MQTT_CLIENT_pubEX(0, QMT_TOPIC_EVENTS, json_str);
            free(json_str);  // 释放内存
            free(Event_json_str);  // 释放内存
            return result;
        }
        free(Event_json_str);  // 释放内存
    }
    return 0;
}

uint8_t MQTT_CLIENT_SubNTPtopic(char* timestamp) {

    debug_Report_Log("CLIENT","Subscribe NTPtopic");

    char stringbuff[Cjson_local_buffer_size];
    snprintf(stringbuff, Cjson_local_buffer_size, "AT+QMTSUB=0,%s,"QMT_TOPIC_NTPRESPONSE",0\r","123");
    return TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,
        M4G_RxBuffer,
        M4G_RxBufferSize,
        TMO_resolve_OkAtBgn,
        100,
        stringbuff);
}
uint8_t MQTT_CLIENT_UNSNTPtopic(char* timestamp) {

    debug_Report_Log("CLIENT","Unsubscribe NTPtopic");

    char stringbuff[Cjson_local_buffer_size];
    snprintf(stringbuff, Cjson_local_buffer_size, "AT+QMTUNS=0,%s,"QMT_TOPIC_NTPRESPONSE",0\r","124");
    return TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,
        M4G_RxBuffer,
        M4G_RxBufferSize,
        TMO_resolve_OkAtBgn,
        100,
        stringbuff);
}
uint8_t MQTT_CLIENT_NTP(Global_data_t *global_data) {
    MQTT_UTILITY_getTime(global_data);
    MQTT_CLIENT_SubNTPtopic(global_data->timestamp);
    HAL_Delay(70);
    debug_Report_Log("CLIENT","Ask for NTP");
    cJSON* root = cJSON_CreateObject();
    char messageIdbuff[128];
    snprintf(messageIdbuff, 128, "%s%s", MAIN_DEVICE_ID, global_data->timestamp);
    cJSON_AddStringToObject(root, "messageId", messageIdbuff);
    cJSON_AddStringToObject(root, "deviceId", MAIN_DEVICE_ID);
    cJSON_AddStringToObject(root, "timestamp", global_data->timestamp);
    char* json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    char stringbuff[Cjson_local_buffer_size];
    strncpy(stringbuff, json_str, Cjson_local_buffer_size);
    free(json_str);
    if(MQTT_CLIENT_pubforNTP(0,QMT_TOPIC_NTP,stringbuff) == 0)
    {

        // TMO_recv_WithResolver(&MO_4G_UART,M4G_RxBuffer,M4G_RxBufferSize, TMO_resolve_QMTRECV_NTP);
        Cjson_ResloverNTR(MQTTResponse_buffer);
        // HAL_Delay(500);
        // MQTT_CLIENT_UNSNTPtopic(global_data->timestamp);
        return 0;
    }
    return 1;
}

uint8_t MQTT_UTILITY_getSIMInfo(Global_data_t *global_data) {


    //get IMSI
    char stringbuff[MAX_BUFFER_SIZE];
    strncpy(stringbuff, ATp("CIMI"), MAX_BUFFER_SIZE);
    TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,M4G_RxBuffer, M4G_RxBufferSize, TMO_resolve_OkAtEnd,
        300, stringbuff);
    if(TMO_state==TMO_STATE_Success) {
        int i=2;
        for(;isdigit(M4G_RxBuffer[i]);i++) {
            global_data->sim_card.IMSI[i-2] = M4G_RxBuffer[i];
        }
        global_data->sim_card.IMSI[i]=0;
        debug_Report_Log("CLIENT", global_data->sim_card.IMSI);

    }
    else return 1;



    //get QCCID
    memset(stringbuff,0,MAX_BUFFER_SIZE);
    strncpy(stringbuff, ATp("QCCID"), MAX_BUFFER_SIZE);
    TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,M4G_RxBuffer, M4G_RxBufferSize, TMO_resolve_OkAtEnd,
        300, stringbuff);
    if(TMO_state==TMO_STATE_Success) {
        uint8_t i=10;
        for(;isdigit(M4G_RxBuffer[i]);i++) {
            global_data->sim_card.ICCID[i-10] = M4G_RxBuffer[i];
        }
        global_data->sim_card.ICCID[i]=0;

        debug_Report_Log("CLIENT", global_data->sim_card.IMSI);
        debug_Report_Log("CLIENT", global_data->sim_card.ICCID);
    }
    else return 2;



    //get MSIDN
    memset(stringbuff,0,MAX_BUFFER_SIZE);
    strncpy(stringbuff, ATp("CNUM"), MAX_BUFFER_SIZE);
    TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,M4G_RxBuffer, M4G_RxBufferSize, TMO_resolve_OkAtEnd,
        300, stringbuff);
    if(TMO_state==TMO_STATE_Success) {
        uint8_t i = 10;
        for(;!(M4G_RxBuffer[i-1]=='\"' && M4G_RxBuffer[i]=='+'); i ++) {if(i > 120) return 0;}
        i++;
        uint8_t base = i;
        for(;M4G_RxBuffer[i]!='\"';i++) {
            global_data->sim_card.MSISDN[i-base] = M4G_RxBuffer[i];
        }
        debug_Report_Log("CLIENT", global_data->sim_card.MSISDN);
    }
    else return 3;



    return 0;
}

uint64_t resolveTimeFromBuffer() {
        // turn yy/mm/dd into timestamp.
        // TODO MAKE IT SHORTER

        uint8_t i = 9;
        uint8_t j = 0;

        static uint16_t year = 2000;
        static uint8_t month = 1;
        static uint8_t day = 1;
        static uint8_t hour= 0;
        static uint8_t minute = 0;
        static uint8_t second= 0;

        uint16_t currentDayInYear = 0 ;
        uint16_t leapDelta = 0;

        char temp[5] = {0};
        if(M4G_RxBuffer[i+1]=='\"') {
            debug_Report_Log("CLIENT", "Fail to get internet time");
            goto END;
        }
        i++;

        for(j=0;j < 4 ;i++,j++) {
            temp[j] = M4G_RxBuffer[i];
        }
        temp[j]='\0';
        year = (uint16_t)atoi(temp);
        i++;

        for(j=0;j < 2 ;i++,j++) {
            temp[j] = M4G_RxBuffer[i];
        }
        temp[j]='\0';
        month = (uint8_t)atoi(temp);
        i++;

        for(j=0;j < 2 ;i++,j++) {
            temp[j] = M4G_RxBuffer[i];
        }
        temp[j]='\0';
        day = (uint8_t)atoi(temp);
        i++;

        for(j=0;j < 2 ;i++,j++) {
            temp[j] = M4G_RxBuffer[i];
        }
        temp[j]='\0';
        hour = (uint8_t)atoi(temp);
        i++;

        for(j=0;j < 2 ;i++,j++) {
            temp[j] = M4G_RxBuffer[i];
        }
        temp[j]='\0';
        minute = (uint8_t)atoi(temp);
        i++;

        for(j=0;j < 2 ;i++,j++) {
            temp[j] = M4G_RxBuffer[i];
        }
        temp[j]='\0';
        second = (uint8_t)atoi(temp);

        if(month <= 2) {
            year--;
        }
        leapDelta = (year - 1968)/4 - (year/100 -19) + (year/400 - 4);
        if(month <= 2) {
            year++;
        }
        switch(month-1) {
            case 11:
                currentDayInYear += 30;
            case 10:
                currentDayInYear += 31;
            case 9:
                currentDayInYear += 30;
            case 8:
                currentDayInYear += 31;
            case 7:
                currentDayInYear += 31;
            case 6:
                currentDayInYear += 30;
            case 5:
                currentDayInYear += 31;
            case 4:
                currentDayInYear += 30;
            case 3:
                currentDayInYear += 31;
            case 2:
                currentDayInYear += 28;
            case 1:
                currentDayInYear += 31;
            default:
                break;
        }

        END:;
        currentDayInYear += day-1;
        return
            (uint64_t)(year-1970) * 31536000000
            + (uint64_t)((uint32_t)currentDayInYear + (uint32_t)leapDelta)*86400000
            + (uint64_t)hour  * 3600000
            + (uint64_t)minute * 60000
            + (uint64_t)second * 1000;

}

uint8_t MQTT_UTILITY_getTime(Global_data_t *global_data) {
    debug_Report_Log("CLIENT", "Get current timestamp");

    TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,M4G_RxBuffer, M4G_RxBufferSize,
        TMO_resolve_OkAtEnd,300, ATp("QLTS"));

    if(TMO_state==TMO_STATE_Success) {
        sprintf(global_data->timestamp,"%lld\0",resolveTimeFromBuffer());
        debug_Report_Log("TIME",global_data->timestamp );
        return 0;
    }
    return 1;
}
uint8_t MQTT_UTILITY_CfgRecvMode() {
    TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,
        M4G_RxBuffer,
        M4G_RxBufferSize,
        TMO_resolve_OkAtBgn,
        100,
        ATp("QMTCLOSE=0"));
        TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,
        M4G_RxBuffer,
        M4G_RxBufferSize,
        TMO_resolve_OkAtBgn,
        100,
        ATp("QMTCFG=\"version\",0,4"));
    return TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,
        M4G_RxBuffer,
        M4G_RxBufferSize,
        TMO_resolve_OkAtBgn,
        100,
        ATp(QMTCFGRECV));
}

uint8_t MQTT_UTILITY_turnOffEcho() {
    char stringbuff[MAX_BUFFER_SIZE];
    strncpy(stringbuff, ATp("ATE0"), MAX_BUFFER_SIZE);
    return TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,
        M4G_RxBuffer,
        M4G_RxBufferSize,
        TMO_resolve_OkAtBgn,
        100,
        stringbuff);
}



uint8_t MQTT_UTILITY_AT() {

    return TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,
        M4G_RxBuffer,
        M4G_RxBufferSize,
        TMO_resolve_OkAtEnd,
        100,
        "AT\r");
}


uint8_t MQTT_UTILITY_AT_Diagnose() {
    MQTT_UTILITY_AT();
    uint8_t flag = 0;
    while (TMO_state!=TMO_STATE_Success) {
        debug_Report_Log("DBG","AT not working, retry ...");
        MQTT_UTILITY_AT();
        flag = 1;
    }
    if(TMO_getReceivedLen() > sizeof("\r\nAT\r\r")) {
        debug_Report_Log("DBG","Unexpected Echo, turing off ...");

        MQTT_UTILITY_turnOffEcho();
        flag = 1;
    }

    return flag;
}

uint8_t MQTT_CLIENT_pubEX(const uint8_t qos, const char * topic,const char *msg) {
    static uint16_t msgid = 1;
    if(msg == NULL) {
        debug_Report_Log("CLIENT","INVALID Data. Can't be null");
        return 3;
    }


    debug_Report_String("[Client]: INVOKE PUBX mode (waiting for \'>\'");

    // reuse of pay load buffer just for length of data,
    // which was originally designed for TMO to process data.
    // NOT SUGGESTED
    // TOBE FIXED
    char CMD_PayLoad[1024];
    char stringbuff[MAX_BUFFER_SIZE];
    memset(CMD_PayLoad,0,1024);
    strncpy(CMD_PayLoad, msg, 1024);

    if(qos == 0)
    {
        snprintf(stringbuff, MAX_BUFFER_SIZE, ATp(QMTPUBEX), 0, qos, topic, strlen(CMD_PayLoad));
        TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,
                                               M4G_RxBuffer,
                                               M4G_RxBufferSize, TMO_resolve_RightArrow,8*1000,
                                               stringbuff);
    }
    else if(qos < 4)
    {
        snprintf(stringbuff, MAX_BUFFER_SIZE, ATp(QMTPUBEX), msgid, qos, topic, strlen(CMD_PayLoad));
        TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,
                                                M4G_RxBuffer,
                                                M4G_RxBufferSize, TMO_resolve_RightArrow,8*1000,
                                                stringbuff);
    }
    else {
        debug_Report_Log("CLIENT","INVALID QoS level");
        return 3;
    }

    if (TMO_state != TMO_STATE_Success) return 1;
    TMO_state=TMO_STATE_Spare;

    TMO_send_WithRecv_WithResolver_TimedOut_v(&MO_4G_UART,M4G_RxBuffer,
                                              M4G_RxBufferSize,
                                              15*1000,
                                              TMO_resolve_PubexCmdResponse,
                                              CMD_PayLoad);
    if(TMO_state!=TMO_STATE_Success) return 2;
    TMO_state=TMO_STATE_Spare;


    msgid++;

    return 0;

}
uint8_t MQTT_CLIENT_pubforNTP(const uint8_t qos, const char * topic,const char *msg) {
    static uint16_t msgidNTP = 1;
    if(msg == NULL) {
        debug_Report_Log("CLIENT","INVALID Data. Can't be null");
        return 3;
    }


    debug_Report_String("[Client]: INVOKE PUBX mode (waiting for \'>\'");

    // reuse of pay load buffer just for length of data,
    // which was originally designed for TMO to process data.
    // NOT SUGGESTED
    // TOBE FIXED
    char CMD_PayLoad[1024];
    char stringbuff[MAX_BUFFER_SIZE];
    memset(CMD_PayLoad,0,1024);
    strncpy(CMD_PayLoad, msg, 1024);

    if(qos == 0)
    {
        snprintf(stringbuff, MAX_BUFFER_SIZE, ATp(QMTPUBEX), 0, qos, topic, strlen(CMD_PayLoad));
        TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,
                                               M4G_RxBuffer,
                                               M4G_RxBufferSize, TMO_resolve_RightArrow,8*1000,
                                               stringbuff);
    }
    else {
        debug_Report_Log("CLIENT","INVALID QoS level");
        return 3;
    }

    if (TMO_state != TMO_STATE_Success) return 1;
    TMO_state=TMO_STATE_Spare;

    TMO_send_WithRecv_WithResolver_TimedOut_v(&MO_4G_UART,M4G_RxBuffer,
                                              M4G_RxBufferSize,
                                              15*1000,
                                              TMO_resolve_QMTRECV_NTP,
                                              CMD_PayLoad);
    if(TMO_state!=TMO_STATE_Success) return 2;
    TMO_state=TMO_STATE_Spare;


    msgidNTP++;

    return 0;

}
Global_data_t Global_MQTTdata;
void Cjson_ResloverNTR(char *buffer)
{
   size_t len = strlen(buffer);
   // 处理 \r\n 结尾
   while (len > 0 && (buffer[len-1] == '\n' || buffer[len-1] == '\r')) {
        buffer[--len] = '\0';
   }
   for(uint8_t i = 0,j=0; i < len; i++)
   {
      if(buffer[i] >= '0' && buffer[i] <= '9')
      {
          Global_MQTTdata.timestamp[j] = buffer[i];
          j++;
      }
   }
   debug_Report_Log("CLIENT_NTPtime", Global_MQTTdata.timestamp);
   memset(buffer,0,len);

}

//
// uint8_t MQTT_PUB_DATA(const uint8_t *load, ...){
//     va_list la;
//     va_start(la,load);
//     debug_Report_String("[Client]: INVOKE PUBX mode (waiting for \'>\'");
//     extern uint8_t CMD_PayLoad[1024];
//
//     extern Global_data_t global_data;
//
//     vsprintf(CMD_PayLoad ,(const char *)load,la);
//
//     TMO_send_WithRecv_WithResolver_TimedOut(8*1000,
//                                    TMO_resolve_RightArrow,
//                                    ATp(QMTPUBEX),
//                                    strlen(CMD_PayLoad));
//     if (TMO_state != TMO_STATE_Success) {
//         return 1;
//     }
//
//
//     TMO_send_WithRecv_WithResolver_TimedOut_v(15*1000,TMO_resolve_PubexCmdResponse,
//                                      (const char *)load,la);
//     if(TMO_state!=TMO_STATE_Success) {
//         return 2;
//     }
//     va_end(la);
//
//     return 0;
// }

void MQTT_TEST(char* buffer)
{
    buffer[strlen(buffer)] = '\r';
    buffer[strlen(buffer)] = '\0';
    TMO_send_WithRecv_WithResolver_TimedOut(&MO_4G_UART,M4G_RxBuffer,M4G_RxBufferSize, TMO_resolve_OkAtEnd,
       1*1000, buffer);
    memset(buffer,0,strlen(buffer));
}
