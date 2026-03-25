/**
 * Marcos needed by MQTT commands.
 * Hyper Parameters are pre-determined burning.
 */

#ifndef MQTT_CMDS_H
#define MQTT_CMDS_H

#include "cJSON.h"
#include "stdarg.h"
#include "stm32f1xx_hal.h"
/**
 * TODO
 *  These Hyper Parameters should be set to
 *  corresponding values in release versions.
 *  And, if mass production of this device is needed.
 *  It might needs other ways for program to
 *  acquire those data.
 */
//>>> Hyper parameters >>>
// MQTT客户端标识符
#define CLIENT_IDENTIFIER "test001"
// MQTT服务器域名
#define SERVER_HOST_NAME "aiotprepvc.tower0788.cn"
// MQTT主设备ID / MQTT账户名
#define MAIN_DEVICE_ID "TTE0101LT2501000001"
// MQTT账户密码
#define MAIN_DEVICE_SECRET "ztcke18dbwsqu855"
// 子设备ID模板
#define SUB_DEVICE_IDS "TTE0102LT2501000001"
//系统类型
#define SystemType "LT Solar System"
//软件名称
#define SoftName "LT Solar Controller"
//软件版本
#define SoftwareVersion "alpha.1"
//控制器厂家
/**
 * full name:
 * "Tianjin Lantian Solar Tech .co, Ltd."
 */
#define ControllerProducer "LT"
//控制器型号
#define ControllerType "GPM-8"
//<<< Hyper parameters <<<


#define ATp(x) "AT+"x"\r"
#define RN_Brace(x) "\r\n"x"\r\n"
#define RECVHEAD(x) "\r\n"x":"

//COMMANDS with their PARAMS

#define MQTTOPEN "QMTOPEN" "=" "0,\""SERVER_HOST_NAME"\",1883"

#define MQTTCLOSE "QMTCLOSE" "=" "0"

#define MQTTCONN "QMTCONN" "=" "0,\"" CLIENT_IDENTIFIER "\",\"" MAIN_DEVICE_ID "\",\"" MAIN_DEVICE_SECRET "\""

#define QMTPUBEX "QMTPUBEX" "=" "0,%d,%d,1,%s,%d"

#define QMTCFGRECV "QMTCFG" "=" "\"recv/mode\",0,0,1"
//>>> TOPICS >>>
#define QMT_TOPIC_Properties     "\"ctiot/upload/7/0101/"MAIN_DEVICE_ID"/property/upload\""
#define QMT_TOPIC_Online         "\"ctiot/upload/7/0101/"MAIN_DEVICE_ID"/online/report\""
#define QMT_TOPIC_EVENTS         "\"ctiot/upload/7/0101/"MAIN_DEVICE_ID"/event/upload\""
#define QMT_TOPIC_NTP            "\"ctiot/upload/7/0101/"MAIN_DEVICE_ID"/ntp/request\""
#define QMT_TOPIC_NTPRESPONSE    "\"ctiot/download/7/0101/"MAIN_DEVICE_ID"/ntp/response\""
#define QMT_TOPIC_OTA_VERSION    "\"ctiot/upload/7/0101/"MAIN_DEVICE_ID"/ota/version\""
//<<< TOPICS <<<


//>>> MESSAGE TEMPLATES >>>
/**
 * TODO
 *  # A QUESTION TO BE SOLVED:
 *  ___________________________________________________________________
 *  All these message templates has placeholders like %s and %d,
 *  and it seems that making them into MARCOS might be INCONVENIENT.
 *  Should they be converted into METHODS that returns
 *  (char (const *)), while all these strings with
 *  awkward and disordered placeholders are stored PRIVATELY?
 *  Or Should they be encapsulated in MQTT_CLIENT_SendData_XXX methods?
 *  ___________________________________________________________________
 *  An early thanks for solving my question!
 */


char* QMT_MSG_Online_cJSON(const char* timestamp);


char* QMT_MSG_SubDevice_cJSON(const char* timestamp, const uint8_t id, const char* properties);

char* QMT_MSG_SubEvent_cJSON(const char* timestamp, const uint8_t id, const char* properties);

char* QMT_MSG_Main_cJSON(const char* timestamp, const char* properties);
//<<< MESSAGE TEMPLATES <<<




//>>> PROPERTIES >>>

/**
 * TODO
 *  一个4G板对应的汇流板应该只有一个, 但是需要
 *  上传“汇流板个数”作为参数. 也许可以和铁塔平台
 *  沟通一下把这个参数去掉？
 */



char* QMT_PROPERTIES_MainInfo_Producer_cJSON();
/**
 * IMSI
 * ICCID
 * MSISDN (PHONE NUMBER)
 */

char* QMT_PROPERTIES_MainInfo_SIM_cJSON(const char* IMSI, const char* ICCID, const char* MSISDN);

char* QMT_PROPERTIES_MainElectric_cJSON(double TotalPower, double TotalEnergy, double temperature);



char* QMT_PROPERTIES_SubDeviceElectric_cJSON(const uint8_t id,double InputVolt, double OutputVolt, double InputCurrent, double OutputCurrent, double temperature);
//<<< PROPERTIES <<<

/**
 * Event
 **/
#define OV_TemperatureId    "030500900%hhu"
#define LOW_VOLTAGEId       "030501400%hhu"
#define OV_INUPTVOLTAGEId   "030501300%hhu"
#define OV_OUTUPTVOLTAGEId  "030501300%hhu"
#define OV_INCURRENTId      "030501500%hhu"
char* QMT_PROPERTIES_ErrorEvents_cJSON(const uint8_t id, const char* idnumber, const char* timestamp,const uint8_t flag);

#endif //MQTT_CMDS_H
