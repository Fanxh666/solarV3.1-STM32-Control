//
// Created by 24976 on 2025/6/26.
//

#include <stdlib.h>
#include "eeprom.h"

extern I2C_HandleTypeDef hi2c1;

/** 从数据帧提取并存储关键数据
 * frame_data 蓝牙下发配置地址的完整数据包
 * */
void Save_Address_Data(uint8_t *frame_data) {
    DynamicStorage store;

    // 1. 提取数量（帧第4字节）
    store.address_count  = frame_data[3];

    // 2. 验证数量有效性（1-8）
    if(store.address_count  < 1 || store.address_count  > 8) {
        return;
    }

    // 3. 计算有效数据长度
    uint16_t valid_len = store.address_count  * 6;

    // 4. 提取地址数据
    memcpy(store.address_data,  &frame_data[4], valid_len);

    // 5. 填充未使用区域（可选）
    memset(&store.address_data[valid_len],  0xFF, 48 - valid_len);

    // 6. 计算CRC8（关键步骤）
    store.crc8  = crc8((uint8_t*)&store, 1 + valid_len);  // 使用您的CRC8函数

    // 7. 写入主存储区
    HAL_I2C_Mem_Write(&hi2c1, EEPROM_ADDR, MAIN_AREA_START,
                      I2C_MEMADD_SIZE_16BIT, (uint8_t*)&store, STORAGE_SIZE, 100);
    HAL_Delay(5);

    // 8. 写入备份区
    HAL_I2C_Mem_Write(&hi2c1, EEPROM_ADDR, BACKUP_AREA_START,
                      I2C_MEMADD_SIZE_16BIT, (uint8_t*)&store, STORAGE_SIZE, 100);
}

/** 读取并验证数据
 * output:存放读取的配置参数
*/
uint8_t Load_Address_Data(DynamicStorage *output) {
    DynamicStorage loaded;

    // 1. 尝试读取主存储区
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(&hi2c1, EEPROM_ADDR|0x01,
                                                MAIN_AREA_START, I2C_MEMADD_SIZE_16BIT, (uint8_t*)&loaded, STORAGE_SIZE, 100);

    // 2. 验证数据有效性
    if(status == HAL_OK && Validate_Storage(&loaded)) {
        memcpy(output, &loaded, STORAGE_SIZE);
        return 1;
    }

    // 3. 主区失败时读取备份区
    status = HAL_I2C_Mem_Read(&hi2c1, EEPROM_ADDR|0x01,
                              BACKUP_AREA_START, I2C_MEMADD_SIZE_16BIT, (uint8_t*)&loaded, STORAGE_SIZE, 100);

    if(status == HAL_OK && Validate_Storage(&loaded)) {
        memcpy(output, &loaded, STORAGE_SIZE);
        return 1;
    }
    return 0;
}

// 存储数据验证
bool Validate_Storage(DynamicStorage *data) {
    // 检查数量范围
    if(data->address_count < 1 || data->address_count > 8)
        return false;

    // 计算有效数据长度
    uint16_t valid_len = data->address_count * 6;

    // 临时关闭CRC字段计算
    uint8_t temp_crc = data->crc8;
    data->crc8 = 0;

    // 重新计算CRC8
    uint8_t crc_calc = crc8((uint8_t*)data, 1 + valid_len);
    data->crc8 = temp_crc;  // 恢复原始CRC值

    return (crc_calc == data->crc8);
}
/**调试使用，生成数据帧
 * */
void Generate_Test_Frame(uint8_t count, uint8_t *frame) {
    // 帧头
    frame[0] = 0xAA; // 帧头
    frame[1] = 0x10; // 命令字
    frame[2] = count * 6 + 1; // 数据长度
    frame[3] = count; // 数量

    // 生成地址数据
    for(uint8_t i=0; i<count*6; i++) {
        frame[4+i] = rand() % 256; // 随机地址
    }

    // 计算校验（完整帧）
    uint8_t crc = crc8(&frame[1], frame[2]); // 从命令字开始
    frame[4+count*6] = crc; // 校验码
    frame[5+count*6] = 0x55; // 帧尾
}