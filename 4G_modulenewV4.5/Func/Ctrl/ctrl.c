#include "MQTT.h"
#include "stm32f1xx_hal.h"
#include "ctrl.h"
#include "debug.h"
#include "TMO.h"
#include "string.h"

extern UART_HandleTypeDef MO_485_UART;
extern Global_data_t global_data;
extern LocalCom_Frame_t LC_Buffer;
extern uint8_t SendSubDataFlag;
extern SubDeviceElectricMessage SubDeviceData[8];

void CTR_loop();

void CTR_setUp_4GBasic() {
    while(MQTT_setUp()) {
        debug_Report_Log("MAIN","Setting up telecom module fail, retry");
        //todo add a counter
        HAL_Delay(800);
    }
}

void CTR_setUp_MqttClient() {

    debug_Report_Log("MAIN","Setting up Mqtt client.");
    while (MQTT_CLIENT_setUp()) {
        debug_Report_Log("MAIN","Setting up MQTT client fail, retry");
        HAL_Delay(800);
    }

    MQTT_UTILITY_getSIMInfo(&global_data);

    debug_Report_Log("MAIN","Getting chronic consts");
    MQTT_UTILITY_getSIMInfo(&global_data);

    debug_Report_Log("MAIN","Sending Online message");
    MQTT_CLIENT_sendOnlineMsg(&global_data);

    debug_Report_Log("MAIN","Sending OTA version");
    MQTT_CLIENT_sendOTA_Version(&global_data);

    debug_Report_Log("MAIN","Sending chronic consts");
    MQTT_CLIENT_sendData_MainDeviceSim(&global_data);
    MQTT_CLIENT_sendData_MainDeviceProducer(&global_data);
}


void CTR_setUp(){

    CTR_setUp_4GBasic();
    CTR_setUp_MqttClient();

    CTR_loop();
}



//TODO: make it readable
uint8_t state = 0;

void CTR_loop() {
    extern LocalCom_Frame_t LC_Buffer;
    uint32_t ticks = HAL_GetTick();
    MQTT_CLIENT_NTP(&global_data);
    while(1)
    {

        // if(HAL_GetTick() - ticks > CTR_ReportEtcDataIntervals)
        // {
        //     ticks = HAL_GetTick();
        //
        //     MQTT_CLIENT_sendData_MainDeviceSim(&global_data);
        //     MQTT_CLIENT_sendData_MainDeviceProducer(&global_data);
        // }
        if(SendSubDataFlag > 0) {

            MQTT_UTILITY_AT_Diagnose();
            for(uint8_t i = 0; i < 8; i++) {
                MQTT_CLIENT_sendData_CurrentlyStoredSubDevice(&global_data,&SubDeviceData[i]);
            }
            memset(&SubDeviceData, 0, sizeof(SubDeviceData));
            MQTT_CLIENT_sendData_MainDeviceElectric(&global_data,&LC_Buffer);
            if(SendSubDataFlag == 2)
            {
                MQTT_CLIENT_sendData_MainDeviceSim(&global_data);
                MQTT_CLIENT_sendData_MainDeviceProducer(&global_data);
            }
            SendSubDataFlag = 0;
        }
        extern uint8_t LC_isReceived;
        if(!LC_isReceived) goto END;

        {
            // MQTT_TEST((char*)&LC_Buffer);
            switch (LC_Buffer.msgType) {

                case LC_SubEleProperties:
                    // MQTT_UTILITY_AT_Diagnose();
                    // state = MQTT_CLIENT_sendData_CurrentlyStoredSubDevice(&global_data,&LC_Buffer);
                break;

                case LC_MainEleProperties:
                    // MQTT_UTILITY_AT_Diagnose();
                    // state = MQTT_CLIENT_sendData_MainDeviceElectric(&global_data,&LC_Buffer);
                break;

                case LC_ErrorEvents:
                    state = MQTT_CLIENT_sendData_ErrorEvents(&global_data,&LC_Buffer);
                // TODO
                break;

                default:
                    break;
            }
        }
        if( state == 2 || state == 1) {
            MQTT_setUp();
            MQTT_CLIENT_setUp();
        }

        END:
        LocalCom_keepListen();
    }
}