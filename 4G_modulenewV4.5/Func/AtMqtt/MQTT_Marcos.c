//
// Created by PC on 25-3-28.
//
#include "MQTT_Marcos.h"

#include <stdio.h>

#include "stdarg.h"

#include "stm32f1xx_hal.h"
char* QMT_MSG_Online_cJSON(const char* timestamp) {
    // 创建根 JSON 对象
    cJSON* root = cJSON_CreateObject();

    // 添加 deviceId 字段
    cJSON_AddStringToObject(root, "deviceId", MAIN_DEVICE_ID);

    // 添加 timestamp 字段
    cJSON_AddStringToObject(root, "timestamp", timestamp);

    // 添加 status 字段
    cJSON_AddNumberToObject(root, "status", 1);

    // 将 JSON 对象转换为字符串
    char* json_str = cJSON_PrintUnformatted(root);


    // 删除 JSON 对象，释放内存
    cJSON_Delete(root);

    return json_str;
}

char* QMT_MSG_Main_cJSON(const char* timestamp, const char* properties) {
    // 创建根 JSON 对象
    cJSON* root = cJSON_CreateObject();

    // 添加 deviceId 字段
    cJSON_AddStringToObject(root, "deviceId", MAIN_DEVICE_ID);

    // 添加 isSubDevice 字段
    cJSON_AddNumberToObject(root, "isSubDevice", 0);

    // 添加 isFull 字段
    cJSON_AddNumberToObject(root, "isFull", 0);

    // 添加 timestamp 字段
    cJSON_AddStringToObject(root, "timestamp", timestamp);

    // 添加 properties 字段
    cJSON* properties_json = cJSON_Parse(properties);
    if (properties_json) {
        cJSON_AddItemToObject(root, "properties", properties_json);
    } else {
        // 若解析失败，添加一个空对象
        cJSON_AddObjectToObject(root, "properties");
    }

    // 将 JSON 对象转换为字符串
    char* json_str = cJSON_PrintUnformatted(root);

    // 删除 JSON 对象，释放内存
    cJSON_Delete(root);

    return json_str;
}

char* QMT_MSG_SubDevice_cJSON(const char* timestamp, const uint8_t id, const char* properties) {
    // 创建根 JSON 对象
    cJSON* root = cJSON_CreateObject();

    // 添加 deviceId 字段
    cJSON_AddStringToObject(root, "deviceId", MAIN_DEVICE_ID);

    // 添加 isSubDevice 字段
    cJSON_AddNumberToObject(root, "isSubDevice", 1);

    // 添加 isFull 字段
    cJSON_AddNumberToObject(root, "isFull", 0);

    // 添加 timestamp 字段
    cJSON_AddStringToObject(root, "timestamp", timestamp);

    // 创建 subDeviceList 数组
    cJSON* subDeviceList = cJSON_CreateArray();
    cJSON_AddItemToObject(root, "subDeviceList", subDeviceList);

    // 创建第一个子设备对象
    cJSON* firstSubDevice = cJSON_CreateObject();
    cJSON_AddStringToObject(firstSubDevice, "subDeviceId", SUB_DEVICE_IDS);

    // 解析 properties 为 JSON 对象
    cJSON* properties_json = cJSON_Parse(properties);
    if (properties_json) {
        cJSON_AddItemToObject(firstSubDevice, "properties", properties_json);
    } else {
        // 若解析失败，添加一个空对象
        cJSON_AddObjectToObject(firstSubDevice, "properties");
    }

    // 将第一个子设备对象添加到 subDeviceList 数组中
    cJSON_AddItemToArray(subDeviceList, firstSubDevice);

    // 将 JSON 对象转换为字符串
    char* json_str = cJSON_PrintUnformatted(root);

    // 删除 JSON 对象，释放内存
    cJSON_Delete(root);

    return json_str;
}

char* QMT_MSG_SubEvent_cJSON(const char* timestamp, const uint8_t id, const char* properties) {
    // 创建根 JSON 对象
    cJSON* root = cJSON_CreateObject();

    // 添加 deviceId 字段
    cJSON_AddStringToObject(root, "deviceId", MAIN_DEVICE_ID);

    // 添加 isSubDevice 字段
    cJSON_AddNumberToObject(root, "isSubDevice", 1);

    //添加SubDeviceId字段
    char SubDeviceid[32];
    snprintf(SubDeviceid, 32,SUB_DEVICE_IDS, id);
    cJSON_AddStringToObject(root, "subDeviceId", SubDeviceid);

    // 添加 timestamp 字段
    cJSON_AddStringToObject(root, "timestamp", timestamp);

    // 创建 event 数组
    cJSON* eventList = cJSON_CreateArray();
    cJSON_AddItemToObject(root, "events", eventList);

    // 解析 properties 为 JSON 对象
    cJSON* properties_json = cJSON_Parse(properties);
    if (properties_json) {
        cJSON_AddItemToArray(eventList, properties_json);
    } else {
        // 若解析失败，添加一个空对象
        cJSON_AddObjectToObject(eventList, NULL);
    }

    // 将 JSON 对象转换为字符串
    char* json_str = cJSON_PrintUnformatted(root);

    // 删除 JSON 对象，释放内存
    cJSON_Delete(root);

    return json_str;
}

char* QMT_PROPERTIES_MainInfo_Producer_cJSON() {
    // 创建一个 JSON 数组
    cJSON* array = cJSON_CreateArray();

    // 创建第一个 JSON 对象
    cJSON* item1 = cJSON_CreateObject();
    cJSON_AddStringToObject(item1, "id", "0305101001");
    cJSON_AddStringToObject(item1, "value", SystemType);
    cJSON_AddItemToArray(array, item1);

    // 创建第二个 JSON 对象
    cJSON* item2 = cJSON_CreateObject();
    cJSON_AddStringToObject(item2, "id", "0305105001");
    cJSON_AddStringToObject(item2, "value", SoftwareVersion);
    cJSON_AddItemToArray(array, item2);

    // 创建第三个 JSON 对象
    cJSON* item3 = cJSON_CreateObject();
    cJSON_AddStringToObject(item3, "id", "0305107001");
    cJSON_AddStringToObject(item3, "value", ControllerProducer);
    cJSON_AddItemToArray(array, item3);

    // 创建第四个 JSON 对象
    cJSON* item4 = cJSON_CreateObject();
    cJSON_AddStringToObject(item4, "id", "0305108001");
    cJSON_AddStringToObject(item4, "value", ControllerType);
    cJSON_AddItemToArray(array, item4);

    // 创建第五个 JSON 对象
    cJSON* item5 = cJSON_CreateObject();
    cJSON_AddStringToObject(item5, "id", "0305112001");
    cJSON_AddNumberToObject(item5, "value", 1);
    cJSON_AddItemToArray(array, item5);

    // 将 JSON 数组转换为字符串
    char* json_str = cJSON_PrintUnformatted(array);

    // 删除 JSON 数组，释放内存
    cJSON_Delete(array);

    return json_str;
}

char* QMT_PROPERTIES_MainInfo_SIM_cJSON(const char* IMSI, const char* ICCID, const char* MSISDN) {
    // 创建一个 JSON 数组
    cJSON* array = cJSON_CreateArray();

    // 创建第一个 JSON 对象
    cJSON* item1 = cJSON_CreateObject();
    cJSON_AddStringToObject(item1, "id", "0305102001");
    cJSON_AddStringToObject(item1, "value", IMSI);
    cJSON_AddItemToArray(array, item1);

    // 创建第二个 JSON 对象
    cJSON* item2 = cJSON_CreateObject();
    cJSON_AddStringToObject(item2, "id", "0305103001");
    cJSON_AddStringToObject(item2, "value", ICCID);
    cJSON_AddItemToArray(array, item2);

    // 创建第三个 JSON 对象
    cJSON* item3 = cJSON_CreateObject();
    cJSON_AddStringToObject(item3, "id", "0305104001");
    cJSON_AddStringToObject(item3, "value", MSISDN);
    cJSON_AddItemToArray(array, item3);

    // 将 JSON 数组转换为字符串
    char* json_str = cJSON_PrintUnformatted(array);

    // 删除 JSON 数组，释放内存
    cJSON_Delete(array);

    return json_str;
}

char* QMT_PROPERTIES_MainElectric_cJSON(double TotalPower, double TotalEnergy, double temperature) {
    // 创建一个 JSON 数组
    cJSON* array = cJSON_CreateArray();

    // 创建第一个 JSON 对象
    cJSON* item1 = cJSON_CreateObject();
    cJSON_AddStringToObject(item1, "id", "0305109001");
    cJSON_AddNumberToObject(item1, "value", TotalPower);
    cJSON_AddItemToArray(array, item1);

    // 创建第二个 JSON 对象
    cJSON* item2 = cJSON_CreateObject();
    cJSON_AddStringToObject(item2, "id", "0305110001");
    cJSON_AddNumberToObject(item2, "value", TotalEnergy);
    cJSON_AddItemToArray(array, item2);

    // 创建第三个 JSON 对象
    cJSON* item3 = cJSON_CreateObject();
    cJSON_AddStringToObject(item3, "id", "0305117001");
    cJSON_AddNumberToObject(item3, "value", temperature);
    cJSON_AddItemToArray(array, item3);

    // 将 JSON 数组转换为字符串
    char* json_str = cJSON_PrintUnformatted(array);

    // 删除 JSON 数组，释放内存
    cJSON_Delete(array);

    return json_str;
}

char* QMT_PROPERTIES_SubDeviceElectric_cJSON(const uint8_t id,double InputVolt, double OutputVolt, double InputCurrent, double OutputCurrent, double temperature) {
    // 创建一个 JSON 数组
    cJSON* array = cJSON_CreateArray();

    // 创建第一个 JSON 对象
    cJSON* item1 = cJSON_CreateObject();
    char id1[11];
    snprintf(id1, 11, "030511800%hhu", id);
    cJSON_AddStringToObject(item1, "id", id1);
    cJSON_AddNumberToObject(item1, "value", InputVolt);
    cJSON_AddItemToArray(array, item1);

    // 创建第二个 JSON 对象
    cJSON* item2 = cJSON_CreateObject();
    char id2[11];
    snprintf(id2, 11, "030512000%hhu", id);
    cJSON_AddStringToObject(item2, "id", id2);
    cJSON_AddNumberToObject(item2, "value", OutputVolt);
    cJSON_AddItemToArray(array, item2);

    // 创建第三个 JSON 对象
    cJSON* item3 = cJSON_CreateObject();
    char id3[11];
    snprintf(id3, 11, "030511900%hhu", id);
    cJSON_AddStringToObject(item3, "id", id3);
    cJSON_AddNumberToObject(item3, "value", InputCurrent);
    cJSON_AddItemToArray(array, item3);

    // 创建第四个 JSON 对象
    cJSON* item4 = cJSON_CreateObject();
    char id4[11];
    snprintf(id4, 11, "030512100%hhu", id);
    cJSON_AddStringToObject(item4, "id", id4);
    cJSON_AddNumberToObject(item4, "value", OutputCurrent);
    cJSON_AddItemToArray(array, item4);

    // 创建第五个 JSON 对象
    cJSON* item5 = cJSON_CreateObject();
    char id5[11];
    snprintf(id5, 11, "030511700%hhu", id);
    cJSON_AddStringToObject(item5, "id", id5);
    cJSON_AddNumberToObject(item5, "value", temperature);
    cJSON_AddItemToArray(array, item5);

    // 将 JSON 数组转换为字符串
    char* json_str = cJSON_PrintUnformatted(array);

    // 删除 JSON 数组，释放内存
    cJSON_Delete(array);

    return json_str;
}

char* QMT_PROPERTIES_ErrorEvents_cJSON(const uint8_t id, const char* idnumber, const char* timestamp,const uint8_t flag) {
    cJSON *root = cJSON_CreateObject();
    char id1[11];
    snprintf(id1, 11, idnumber, id);
    cJSON_AddStringToObject(root, "id", id1);
    cJSON_AddStringToObject(root, "time", timestamp);
    cJSON_AddNumberToObject(root, "flag", flag);

    char *json_str = cJSON_Print(root);
    cJSON_Delete(root);
    return json_str;
}
