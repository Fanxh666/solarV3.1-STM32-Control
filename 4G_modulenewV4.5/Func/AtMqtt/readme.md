# 4G 模块部分程序。
## 文件结构

- ``MQTT`` 是控制4g板的程序的主要部分。
- ``MQTT_Marcos`` 存储了各种json模板，使用宏存储json有好多缺陷（后续可能要用cjson重写）（抱歉）
- ``MQTT_TMO_Rsov_methods`` 有各种解析函数，在接收时每一毫秒都被调用一次，用来解析受到的消息有没有完成

## 功能实现原理

### 从串口发送数据到4g模块
使用 `TMO_***`函数，来发送数据到4g模块，并解析到缓存区里面

### 询问各种非mqtt相关数据的函数
这些函数以 ``MQTT_UTILITIY_***`` 开始，用来询问诸如sim卡号和日期等数据。


### MQTT服务相关
程序需要先通过配置网络和登录客户端来登录到服务器。
这些函数以 `MQTT_CLIENT_***` 开始。

### 发送推送
在mqtt服务相关的函数中， 有一个私有函数(仅能在`MQTT.c`使用)用来向指定topic发送数据
```c++
uint8_t MQTT_CLIENT_pubEX(uint8_t qos,
                          const uint8_t * topic, 
                          const uint8_t *msg, ...);
```
用来发送数据字符串 ``msg`` 到 ``topic``。使用方法与 ``printf``
相同的可变参数，``msg``里面有各种`%s`， `%d` 等格式控制符。

声明一个发送sim卡数据的函数就可以这样声明：
```c++
uint8_t MQTT_CLIENT_sendData_MainDeviceSim(Global_data_t *global_data) {
    MQTT_UTILITY_getTime(global_data);

    debug_Report_Log("CLIENT","pub sim info");
    return MQTT_CLIENT_pubEX(0,QMT_TOPIC_Properties,
                    QMT_MSG_Main(QMT_PROPERTIES_MainInfo_SIM),
                    global_data->timestamp,
                    global_data->sim_card.IMSI,
                    global_data->sim_card.ICCID,
                    global_data->sim_card.MSISDN);
}
```
其json模板宏
```c++
#define QMT_MSG_Main(properties) \
    "{"\
        "\"deviceId\": \"" MAIN_DEVICE_ID "\","\
        "\"isSubDevice\": 0,"\
        "\"isFull\": 0,"\
        "\"timestamp\": %s,"\
        "\"properties\":" properties\
    "}"


#define QMT_PROPERTIES_MainInfo_SIM \
    "[{\"id\":\"0305102001\",\"value\":%s},"\
     "{\"id\":\"0305103001\",\"value\":%s},"\
     "{\"id\":\"0305104001\",\"value\":%s}]"
```
