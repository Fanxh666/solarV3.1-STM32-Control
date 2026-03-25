/**
  ******************************************************************************
  * @file    MQTT.h
  * @brief This file contains all of the following function prototypes:
  *        Initialize 4G module，
  *        logging to designed Server
  *        Upload main module data.
  *        upload sub device data.
  *        Upload power and total energy
  *        detect sim info with command
  ******************************************************************************
  * @attention
  *
  ******************************************************************************
  */


#ifndef MQTT_H
#define MQTT_H


#include "stdint.h" // integer types
#include "global_data.h"           // data types
#include "localcom_485.h"

#define NONE_FAULT 0x00
#define FAULT_OV_INPUT_CURRENT   0x01
#define FAULT_OV_INPUT_VOLTAGE   0x02
#define FAULT_OV_OUTPUT_CURRENT   0x03
#define FAULT_OV_OUTPUT_VOLTAGE   0x04
#define FAULT_LOW_VOLTAGE  0x05
#define FAULT_OV_TEMP      0x06


/**
 * @brief Init the Basics.\n
 * 1.Turn off AT-echo (ATE0).\n
 * 2.Check The Signal.\n
 * TODO: recon the SIM info
 */
uint8_t MQTT_setUp();

/**
 * @brief Connect the client to the server.\n
 * 1.Open the net.\n
 * 2.Conn to the server.
 */
uint8_t MQTT_CLIENT_setUp();

/**
 * @brief Send the online message to the server.\n
 */
uint8_t MQTT_CLIENT_sendOnlineMsg(Global_data_t *global_data);

uint8_t MQTT_CLIENT_sendOTA_Version(Global_data_t *global_data);



/**
 * Send the producer name info to server
 * @param global_data
 * @return
 */
uint8_t MQTT_CLIENT_sendData_MainDeviceProducer(Global_data_t *global_data);

/**
 * Send the Main device sim info to server
 * @param global_data
 * @return
 */
uint8_t MQTT_CLIENT_sendData_MainDeviceSim(Global_data_t *global_data);

/**
 * Send Main device's electiric info to server.
 * @param global_data
 * @param message
 * @return
 */
uint8_t MQTT_CLIENT_sendData_MainDeviceElectric(Global_data_t *global_data, LocalCom_Frame_t *message);


/**
 * Send sub device's electiric info stored in message to server.
 * @param global_data
 * @param message
 * @return
 */
uint8_t MQTT_CLIENT_sendData_CurrentlyStoredSubDevice(Global_data_t *global_data,SubDeviceElectricMessage *message);


uint8_t MQTT_CLIENT_sendData_ErrorEvents(Global_data_t *global_data, LocalCom_Frame_t *message);

/**
 * SendQuery to 4G module and get SIM info then register it into global data.
 * @param global_data addr of global data
 * @return error code
 */
uint8_t MQTT_UTILITY_getSIMInfo(Global_data_t *global_data);

/**
 * SendQuery to 4G module and get time, resolve it to sting, store it in global data.
 * @param global_data
 * @return errorcode
 */
uint8_t MQTT_UTILITY_getTime(Global_data_t *global_data);


/**
 * ATE0 command
 * @return errorcode
 */
uint8_t MQTT_UTILITY_turnOffEcho();

/**
 * Diagnose if AT command is effective
 * @return Diagnose result
 */
uint8_t MQTT_UTILITY_AT_Diagnose();


/**
 * @brief block till RDY happens
 * @return
 */
uint8_t MQTT_UTILITY_waitForRDY();

uint8_t MQTT_CLIENT_NTP(Global_data_t *global_data);
void MQTT_TEST(char* buffer);
#endif
