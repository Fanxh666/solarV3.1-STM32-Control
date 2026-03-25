//
// Created by 24976 on 2025/6/26.
//

#ifndef HUILIUV3_EEPROM_H
#define HUILIUV3_EEPROM_H

#include "main.h"
#include <string.h>
#include "ble.h"


#pragma pack(push, 1)  // 禁用字节对齐
typedef struct {
    uint8_t   address_count;       // 地址数量（1-8）
    uint8_t   address_data[48];    // 地址数据池（最大48字节）
    uint8_t   crc8;                // 使用您的CRC8算法校验
} DynamicStorage;
#pragma pack(pop)  // 恢复默认对齐
#define STORAGE_SIZE  sizeof(DynamicStorage)  // 1+48+1=50字节

#define EEPROM_ADDR        0xA0    // 器件地址
#define MAIN_AREA_START    0x0000  // 适配器地址数据主存储区起始地址
#define BACKUP_AREA_START  0x0080  // 适配器地址数据备份存储区起始地址


void Save_Address_Data(uint8_t *frame_data);
uint8_t Load_Address_Data(DynamicStorage *output);
bool Validate_Storage(DynamicStorage *data);
void Generate_Test_Frame(uint8_t count, uint8_t *frame);

#endif //HUILIUV3_EEPROM_H
