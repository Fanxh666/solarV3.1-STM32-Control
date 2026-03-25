#include "PLC_645.h"
#include "stm32f1xx_hal.h"
#include "string.h"
#include "com.h"
#include "eeprom.h"

PLC645Handle hPLC645;
WorkingData_t PLC_status_data;

uint8_t ReadMainDeviceFlag = 0;
uint8_t PLC_Generate_CRC8(const uint8_t *data, const uint8_t len);
static uint8_t plc_local_address[6] = PLC_LOCAL_ADDRESS_DEFAULT;
static const uint8_t plc_manual_addr_table[MAXQuantity_Of_Slaves][6] = PLC_MANUAL_ADDR_TABLE_DEFAULT;

#ifdef _PLC_SLAVE_

uint8_t addr = 0x01;

void PLC645Init(void)
{
    uint8_t temp[4];
    temp[0] = HAL_GPIO_ReadPin(MYADDRESSBIT0PORT, MYADDRESSBIT0PIN);
    temp[1] = HAL_GPIO_ReadPin(MYADDRESSBIT1PORT, MYADDRESSBIT1PIN);
    temp[2] = HAL_GPIO_ReadPin(MYADDRESSBIT2PORT, MYADDRESSBIT2PIN);
    temp[3] = HAL_GPIO_ReadPin(MYADDRESSBIT3PORT, MYADDRESSBIT3PIN);
    MYADDRESS = temp[3] + temp[2] * 2 + temp[1] * 4 + temp[0] * 8;
    HAL_UARTEx_ReceiveToIdle_DMA(&PLChuart, hPLC645.rx_buf, sizeof(hPLC645.rx_buf));
}
#endif

#ifdef _PLC_MASTER_

#include "485.h"
#include "DLT645.h"

S485_Data_t S485_Data;


static uint8_t PLC_AddrCnt = 0;

uint8_t NestSlave = 1;
uint8_t questcent = 0;
uint8_t mesid = 0;
uint16_t dataOfSlave[MAXQuantity_Of_Slaves][7];

void Updata_PLC_Subnumber(void)
{
#if PLC_ADDR_TABLE_SOURCE_CODE
    hPLC645.slave_count = PLC_MANUAL_SLAVE_COUNT;
    memcpy(hPLC645.Addrsheet, plc_manual_addr_table, sizeof(plc_manual_addr_table));
#else
    DynamicStorage tempaddr;
    if (Load_Address_Data(&tempaddr))
    {
        hPLC645.slave_count = tempaddr.address_count;
        memcpy(hPLC645.Addrsheet, tempaddr.address_data, sizeof(tempaddr.address_data));
    }
    else
    {
        hPLC645.slave_count = 0;
        memset(hPLC645.Addrsheet, 0, sizeof(hPLC645.Addrsheet));
    }
#endif
}

void PLC645Init(void)
{
    HAL_UARTEx_ReceiveToIdle_DMA(&PLChuart, hPLC645.rx_buf, sizeof(hPLC645.rx_buf));
    Updata_PLC_Subnumber();
}

#endif


void PLC_Creat645Frame(const uint8_t *TargetAddress, const uint8_t FuncCode, uint8_t datalengtn, const uint8_t *data)
{
    //前导码
    for(int i = 0; i < 4; i++){hPLC645.tx_buf[i] = 0xFE;}
    //起始符
    hPLC645.tx_buf[4] = 0x68;
    //从站地址
    memcpy(&hPLC645.tx_buf[5], TargetAddress, 6);

    hPLC645.tx_buf[11] = 0X68;
    //功能码
    hPLC645.tx_buf[12] = FuncCode;
    //数据域长度
    hPLC645.tx_buf[13] = datalengtn;
    //数据域
    if(data != NULL)
    {
        for(int i = 14; i < 14 + datalengtn; i++){hPLC645.tx_buf[i] = data[i - 14]+0x33;}
    }
    //校验码
    hPLC645.tx_buf[14 + datalengtn] = PLC_Generate_CRC8(hPLC645.tx_buf, 16 + datalengtn);
    //结束符
    hPLC645.tx_buf[15 + datalengtn] = 0x16;
}

void PLCAnswerAddress(void)
{
#ifdef DEBUG_TEST
    printf("PLCAnswerAddress\n");
#endif

    //前导码
    for(int i = 0; i < 4; i++){hPLC645.tx_buf[i] = 0xFE;}
    //起始符
    hPLC645.tx_buf[4] = 0x68;
    //从站地址
#if PLC_LOCAL_ADDRESS_SOURCE_CODE
    memcpy(&hPLC645.tx_buf[5], plc_local_address, sizeof(plc_local_address));
#else
    hPLC645.tx_buf[5] = MYADDRESS;
    for(int i = 6; i < 11; i++){hPLC645.tx_buf[i] = 0x00;}
#endif

    hPLC645.tx_buf[11] = 0X68;
    //功能码
    hPLC645.tx_buf[12] = ANSWERADDR;
    //数据域长度
    hPLC645.tx_buf[13] = 6;
    //数据域
#if PLC_LOCAL_ADDRESS_SOURCE_CODE
    for(int i = 0; i < 6; i++){hPLC645.tx_buf[14 + i] = plc_local_address[i] + 0x33;}
#else
    hPLC645.tx_buf[14] = MYADDRESS + 0x33;
    for(int i = 15; i < 14 + 6; i++){hPLC645.tx_buf[i] = 0x33;}
#endif
    //校验码
    hPLC645.tx_buf[14 + 6] = PLC_Generate_CRC8(hPLC645.tx_buf, 16 + 6);
    //结束符
    hPLC645.tx_buf[15 + 6] = 0x16;
    HAL_UART_Transmit_DMA(&PLChuart, hPLC645.tx_buf, 22);
#ifdef _PLC_MASTER_
    __HAL_TIM_SET_COUNTER(&PLC_htim, 0);          // 重置计数器
    __HAL_TIM_CLEAR_FLAG(&PLC_htim, TIM_FLAG_UPDATE); // 清除更新标志
    HAL_TIM_Base_Start_IT(&PLC_htim); // 启动TIM2中断
#endif
}

/**
 * @brief 找到缓存区数据中的第一个起始符 0x68，并记录其索引
 * @param data 指向要查找的缓存区数据的指针
 * @param len 缓存区数据的长度
 * @return 如果找到起始符，则返回其索引；否则返回 -1
 */
int8_t PLC_FindFirstStartSymbol(const uint8_t *data, const uint8_t len)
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
uint8_t PLC_Generate_CRC8(const uint8_t *data, const uint8_t len)
{
    int8_t startIndex = PLC_FindFirstStartSymbol(data, len); // 调用函数找到起始符索引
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
uint8_t PLC_CheckCRC8(const uint8_t *data,const uint8_t len)
{
    // 计算数据的 CRC8 值
    uint8_t crc = PLC_Generate_CRC8(data, len);
    // 如果计算得到的 CRC8 值与数据帧中最后一个字节的值相等，则校验通过
    if (crc == data[len - 2])
        return 1;
    // 否则校验失败
    return 0;
}
/**
 * @brief 对数据进行解密处理，每个字节减去 0x33
 * @param data 指向要解密的数据缓冲区的指针
 * @param len 数据缓冲区的长度
 * @return 无
 */
void PLC_DataSub33H(uint8_t *data, const uint8_t len)
{
    for (uint8_t i = 0; i < len; i++)
    {
        data[i] -= 0x33; // 每个字节减去0x33
    }
}

#ifdef _PLC_SLAVE_
void PLC645TransparentTranReso(const uint8_t startIndex)
{
#ifdef DEBUG_TEST
    COM_printf("TransparentTranReso\r\n");
#endif
    PLC_DataSub33H(hPLC645.rx_buf + startIndex + DataAddrOffset, hPLC645.rx_buf[startIndex + DataLengthOffset]);
    switch (hPLC645.rx_buf[startIndex + DataFuncCodeOffset])
    {
        case MASTERREAD:
            uint8_t tempdata[12];
            *(uint16_t*)(tempdata) = (uint16_t)(PLC_status_data.InputVoltage * 1000);
            *(uint16_t*)(tempdata + 2) = (uint16_t)(PLC_status_data.OutputVoltage * 1000);
            *(uint16_t*)(tempdata + 4) = (uint16_t)(PLC_status_data.InputCurrent * 1000);
            *(uint16_t*)(tempdata + 6) = (uint16_t)(PLC_status_data.OutputCurrent * 1000);
            *(uint16_t*)(tempdata + 8) = (uint16_t)(PLC_status_data.Temperature * 100);
            *(uint16_t*)(tempdata + 10) = PLC_status_data.ErrorCode;
            PLC_Creat645Frame(MASTERADDR,TRANSPARENTTRANSMISSON,sizeof(tempdata),tempdata);
            HAL_UART_Transmit_DMA(&PLChuart, hPLC645.tx_buf, 16+sizeof(tempdata));
            break;
        default:
            break;
    }
}

/**
 * @brief 从接收到的数据中提取数据域并进行处理
 * @return 无
 */
void PLC645Reso(void)
{
    const uint8_t startIndex = PLC_FindFirstStartSymbol(hPLC645.rx_buf, hPLC645.rx_length); // 调用函数找到起始符索引;

    if (startIndex == -1)
    {
#ifdef DEBUG_TEST
        COM_printf("NofindIndex\r\n");
#endif
        return;
    }
    switch (hPLC645.rx_buf[startIndex + FuncCodeOffset])
    {
        case READADDR:
            PLCAnswerAddress();
            break;
        case TRANSPARENTTRANSMISSON:
            PLC645TransparentTranReso(startIndex);
            break;
        default:
            break;
    }
}
#endif

#ifdef _PLC_MASTER_

void PLCMasterReadData(const uint8_t SlaveAddress)
{
    uint8_t tempdata[2];
    uint8_t address[6];
    tempdata[0] = MASTERREAD;
    tempdata[1] = mesid;

    memcpy(address, &hPLC645.Addrsheet[SlaveAddress*6], 6);
    PLC_Creat645Frame(address,TRANSPARENTTRANSMISSON,sizeof(tempdata),tempdata);
    HAL_UART_Transmit_DMA(&PLChuart, hPLC645.tx_buf, 16+sizeof(tempdata));
}

void PLC645TransparentTranReso(const uint8_t startIndex)
{
#ifdef DEBUG_TEST
    COM_printf("TransparentTranReso\r\n");
#endif
    PLC_DataSub33H(hPLC645.rx_buf + startIndex + DataAddrOffset, hPLC645.rx_buf[startIndex + DataLengthOffset]);


    memcpy(&PLC_status_data.SlaveAddress,&hPLC645.rx_buf[startIndex + DataAddrOffset], 6);


    for(uint8_t i = 0; i < hPLC645.rx_buf[startIndex + DataLengthOffset]; i++)
    {
        ((uint8_t *)dataOfSlave[PLC_AddrCnt])[i] = hPLC645.rx_buf[startIndex + DataAddrOffset+6 + i];
    }
    if(dataOfSlave[PLC_AddrCnt][6] == NONE_FAULT)
    {S485_Data.type = LC_SubEleProperties;}
    else{S485_Data.type = LC_ErrorEvents;}
    memcpy(&S485_Data.subDeviceElectricMessage.id,&PLC_status_data.SlaveAddress,6);
    S485_Data.subDeviceElectricMessage.InputVoltage = dataOfSlave[PLC_AddrCnt][1]/1000.f;
    S485_Data.subDeviceElectricMessage.OutputVoltage = dataOfSlave[PLC_AddrCnt][2]/1000.f;
    S485_Data.subDeviceElectricMessage.InputCurrent = dataOfSlave[PLC_AddrCnt][3]/1000.f;
    S485_Data.subDeviceElectricMessage.OutputCurrent = dataOfSlave[PLC_AddrCnt][4]/1000.f;
    S485_Data.subDeviceElectricMessage.temperature = dataOfSlave[PLC_AddrCnt][5]/100.f;
    S485_Data.errorCode = (uint8_t)dataOfSlave[PLC_AddrCnt][5];
    S485_Transmit((uint8_t*)&S485_Data,sizeof(S485_Data));


    PLC_AddrCnt++;
    PLC_AddrCnt %= hPLC645.slave_count;

    questcent = 0;

    if(PLC_AddrCnt == 0)
    {
        ReadMainDeviceFlag = 1;
    }

}

/**
 * @brief 从接收到的数据中提取数据域并进行处理
 * @return 无
 */
void PLC645Reso(void)
{
    const uint8_t startIndex = PLC_FindFirstStartSymbol(hPLC645.rx_buf, hPLC645.rx_length); // 调用函数找到起始符索引;

    if (startIndex == -1)
    {
#ifdef DEBUG_TEST
        COM_printf("NofindIndex\r\n");
#endif
        return;
    }
    switch (hPLC645.rx_buf[startIndex + FuncCodeOffset])
    {
        case READADDR:
            PLCAnswerAddress();
            break;
        case TRANSPARENTTRANSMISSON:
            PLC645TransparentTranReso(startIndex);
            break;
        default:
            break;
    }
}
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == PLC_TIM)
    {
        if (hPLC645.slave_count == 0)
        {
            return;
        }
        HAL_TIM_Base_Stop_IT(&PLC_htim);
        questcent++;
        PLCMasterReadData(PLC_AddrCnt);
        if(questcent >=5)
        {
            questcent = 0;

            PLC_AddrCnt++;
            PLC_AddrCnt %= hPLC645.slave_count;

            if(PLC_AddrCnt == 0)
            {
                ReadMainDeviceFlag = 1;
            }
        }
        HAL_TIM_Base_Start_IT(&PLC_htim);
    }
}

#endif

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if(huart->Instance == PLCUSART)
    {
        hPLC645.rx_length = Size;
        // 添加传输完成检查
        if(__HAL_DMA_GET_FLAG(huart->hdmarx, __HAL_DMA_GET_TC_FLAG_INDEX(huart->hdmarx))){
            __HAL_DMA_CLEAR_FLAG(huart->hdmarx, __HAL_DMA_GET_TC_FLAG_INDEX(huart->hdmarx));
        }
        if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_12) == GPIO_PIN_SET)//蓝牙未连接
        {
            PLC645Reso();
        }
        else    //蓝牙连接
        {

        }
        memset(hPLC645.rx_buf, 0, sizeof(hPLC645.rx_buf));
        HAL_UARTEx_ReceiveToIdle_DMA(&PLChuart, hPLC645.rx_buf, sizeof(hPLC645.rx_buf));
    }
    if(huart == &S485_HUART)
    {

        //电表数据处理
        hDLT645.rx_length = Size;
        DLT645Reso();
        // 重新启动DMA接收
        HAL_UARTEx_ReceiveToIdle_DMA(&S485_HUART, hDLT645.rx_buf, sizeof(hDLT645.rx_buf));
    }
}
