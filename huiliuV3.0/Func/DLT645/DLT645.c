#include "DLT645.h"
#include "stm32f1xx_hal.h"
#include "string.h"
#include "485.h"
#include "com.h"

extern S485_Data_t S485_Data;

DLT645Handle hDLT645;
DCENERGYMETER DCEnergyData;

uint8_t DLT_Generate_CRC8(const uint8_t *data, const uint8_t len);

void DLT645Init(void)
{
    HAL_UARTEx_ReceiveToIdle_DMA(&S485_HUART, hDLT645.rx_buf, sizeof(hDLT645.rx_buf));
}

void DLT_Creat645Frame(const uint8_t slaveaddress, const uint8_t FuncCode, uint8_t datalengtn, uint8_t *data)
{
    //前导码
    for(int i = 0; i < 4; i++){hDLT645.tx_buf[i] = 0xFE;}
    //起始符
    hDLT645.tx_buf[4] = 0x68;
    //从站地址
    hDLT645.tx_buf[5] = slaveaddress;
    for(int i = 6; i < 11; i++){hDLT645.tx_buf[i] = 0xAA;}

    hDLT645.tx_buf[11] = 0X68;
    //功能码
    hDLT645.tx_buf[12] = FuncCode;
    //数据域长度
    hDLT645.tx_buf[13] = datalengtn;
    //数据域
    for(int i = 14; i < 14 + datalengtn; i++){hDLT645.tx_buf[i] = data[i - 14];}
    //校验码
    hDLT645.tx_buf[14 + datalengtn] = DLT_Generate_CRC8(hDLT645.tx_buf, 16 + datalengtn);
    //结束符
    hDLT645.tx_buf[15 + datalengtn] = 0x16;
}

/**
 * @brief 找到缓存区数据中的第一个起始符 0x68，并记录其索引
 * @param data 指向要查找的缓存区数据的指针
 * @param len 缓存区数据的长度
 * @return 如果找到起始符，则返回其索引；否则返回 -1
 */
int8_t DLT_FindFirstStartSymbol(const uint8_t *data, const uint8_t len)
{
      // 第一个起始符索引
    for (uint8_t Index = 0; Index < len; Index++)
    {
        if (data[Index] == 0x68)
        {
            return Index; // 返回找到的起始符索引
        }
    }
    return -1; // 如果没有找到起始符，返回 -1
}

/**
 * @brief 生成 CRC8 校验值
 * @param data 指向要计算 CRC8 的数据缓冲区的指针
 * @param len 数据缓冲区的长度
 * @return 计算得到的 CRC8 校验值
 */
uint8_t DLT_Generate_CRC8(const uint8_t *data, const uint8_t len)
{
    int8_t startIndex = DLT_FindFirstStartSymbol(data, len); // 调用函数找到起始符索引
    if (startIndex == -1)
    {
        return 0; // 如果没有找到起始符，返回 0
    }

    uint8_t CRC8 = 0; // 初始化校验和为 0
    // 从第一个帧起始符开始计算
    for (uint8_t i = startIndex; i < len - 2; i++)
    {
        CRC8 += data[i]; // 累加每个字节
    }

    // 取模 256，确保结果不超过 256
    CRC8 %= 256;

    return CRC8;
}


/**
 * @brief 检查数据的 CRC8 校验值是否正确
 * @param data 指向要检查 CRC8 的数据缓冲区的指针
 * @param len 数据缓冲区的长度
 * @return 如果 CRC8 校验值正确，返回 1；否则返回 0
 */
uint8_t DLT_CheckCRC8(const uint8_t *data,const uint8_t len)
{
    // 计算数据的 CRC8 值
    uint8_t crc = DLT_Generate_CRC8(data, len);
    // 如果计算得到的 CRC8 值与数据帧中最后一个字节的值相等，则校验通过
    if (crc == data[len - 2])
        return 1;
    // 否则校验失败
    return 0;
}

/**
 * @brief 对数据进行加密处理，每个字节加上 0x33
 * @param data 指向要加密的数据缓冲区的指针
 * @param len 数据缓冲区的长度
 * @return 无
 */
void DataAdd33H(uint8_t *data, const uint8_t len)
{
    for (uint8_t i = 0; i < len; i++)
    {
        data[i] += 0x33; // 每个字节加上0x33
    }
}

/**
 * @brief 对数据进行解密处理，每个字节减去 0x33
 * @param data 指向要解密的数据缓冲区的指针
 * @param len 数据缓冲区的长度
 * @return 无
 */
void DLT_DataSub33H(uint8_t *data, const uint8_t len)
{
    for (uint8_t i = 0; i < len; i++)
    {
        data[i] -= 0x33; // 每个字节减去0x33
    }
}

/**
 * @brief 从接收到的数据中提取数据域并进行解码
 * @return 无
 */
void DLT645Reso(void)
{
    uint8_t startIndex;
    startIndex = DLT_FindFirstStartSymbol(hDLT645.rx_buf, hDLT645.rx_length); // 调用函数找到起始符索引
    if (startIndex == -1)
    {
        COM_printf("NofindIndex\r\n");
        return;
    }
    switch (hDLT645.rx_buf[startIndex + FuncCodeOffset])
    {
        case READDATARESPONLY:
            DLT_DataSub33H(hDLT645.rx_buf + startIndex + DataAddrOffset, hDLT645.rx_buf[startIndex + DataLengthOffset]);
            switch (*(uint32_t *)&hDLT645.rx_buf[startIndex + DataAddrOffset])
            {
                case EMETER_POWER:
                    DCEnergyData.power = (float) ((hDLT645.rx_buf[startIndex + DataAddrOffset + 6] >> 4) * 100000
                                                    + (hDLT645.rx_buf[startIndex + DataAddrOffset + 6] & 0x0F) * 10000
                                                    + (hDLT645.rx_buf[startIndex + DataAddrOffset + 5] >> 4) * 1000
                                                    + (hDLT645.rx_buf[startIndex + DataAddrOffset + 5] & 0x0F) *100
                                                    + (hDLT645.rx_buf[startIndex + DataAddrOffset + 4] >> 4) * 10
                                                    + (hDLT645.rx_buf[startIndex + DataAddrOffset + 4] & 0x0F))/10000;
                    COM_printf("power:%f\r\n",DCEnergyData.power);
                    S485_Data.mainElectricMessage.currentPower = DCEnergyData.power;
                    break;
                case EMETER_VOLTAGE:
                    DCEnergyData.voltage = (float) ((hDLT645.rx_buf[startIndex + DataAddrOffset + 5] >> 4) * 1000
                                                   + (hDLT645.rx_buf[startIndex + DataAddrOffset + 5] & 0x0F) * 100
                                                   + (hDLT645.rx_buf[startIndex + DataAddrOffset + 4] >> 4) * 10
                                                   + (hDLT645.rx_buf[startIndex + DataAddrOffset + 4] & 0x0F))/10;
                    COM_printf("voltage:%f\r\n",DCEnergyData.voltage);
                    break;
                case EMETER_CURRENT:
                    DCEnergyData.current = (float) ((hDLT645.rx_buf[startIndex + DataAddrOffset + 6] >> 4) * 100000
                                                    + (hDLT645.rx_buf[startIndex + DataAddrOffset + 6] & 0x0F) * 10000
                                                    + (hDLT645.rx_buf[startIndex + DataAddrOffset + 5] >> 4) * 1000
                                                    + (hDLT645.rx_buf[startIndex + DataAddrOffset + 5] & 0x0F) *100
                                                    + (hDLT645.rx_buf[startIndex + DataAddrOffset + 4] >> 4) * 10
                                                    + (hDLT645.rx_buf[startIndex + DataAddrOffset + 4] & 0x0F))/1000;
                    COM_printf("current:%f\r\n",DCEnergyData.current);
                    break;
                case EMETER_TOTALENERGY:
                    DCEnergyData.totalenergy = (float) ((hDLT645.rx_buf[startIndex + DataAddrOffset + 7] >> 4) * 10000000
                                                 + (hDLT645.rx_buf[startIndex + DataAddrOffset + 7] & 0x0F) * 1000000
                                                 + (hDLT645.rx_buf[startIndex + DataAddrOffset + 6] >> 4) * 100000
                                                 + (hDLT645.rx_buf[startIndex + DataAddrOffset + 6] & 0x0F) *10000
                                                 + (hDLT645.rx_buf[startIndex + DataAddrOffset + 5] >> 4) * 1000
                                                 + (hDLT645.rx_buf[startIndex + DataAddrOffset + 5] & 0x0F) *100
                                                 + (hDLT645.rx_buf[startIndex + DataAddrOffset + 4] >> 4) * 10
                                                 + (hDLT645.rx_buf[startIndex + DataAddrOffset + 4] & 0x0F))/100;
                COM_printf("totenery:%f\r\n",DCEnergyData.totalenergy);
                S485_Data.mainElectricMessage.totalEnergy = DCEnergyData.totalenergy;
                break;

                default:
                    break;
            }
            break;
        default:
            break;
    }
}


void DLT645ReadData(const uint8_t slaveaddress, const uint8_t datatype)
{
    uint8_t tempTxbuffer[4];

    switch (datatype)
    {
        case READVOLTAGE:
            tempTxbuffer[0] = 0x00;
            tempTxbuffer[1] = 0x01;
            tempTxbuffer[2] = 0x01;
            tempTxbuffer[3] = 0x02;
            break;
        case READCURRENT:
            tempTxbuffer[0] = 0x00;
            tempTxbuffer[1] = 0x01;
            tempTxbuffer[2] = 0x02;
            tempTxbuffer[3] = 0x02;
            break;
        case READPOWER:
            tempTxbuffer[0] = 0x00;
            tempTxbuffer[1] = 0x00;
            tempTxbuffer[2] = 0x03;
            tempTxbuffer[3] = 0x02;
            break;
        case READTOTALENERGY:
            *(uint32_t *)&tempTxbuffer = EMETER_TOTALENERGY;
        default:
            break;
    }
    DataAdd33H(tempTxbuffer, 4);
    DLT_Creat645Frame(slaveaddress, READDATA, 4, tempTxbuffer);

    S485_Transmit((uint8_t*)&hDLT645.tx_buf,16+4);
}
