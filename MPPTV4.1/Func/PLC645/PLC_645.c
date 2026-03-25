#include "PLC_645.h"
#include "stm32f1xx_hal.h"
#include "string.h"
#include "com.h"

extern ErrorStatus_t errorState;
extern PowerData powerData;

uint8_t mes_count = 0;
PLC645Handle hPLC645;
WorkingData_t PLC_status_data;

uint8_t PLC_Generate_CRC8(const uint8_t *data, const uint8_t len);
static uint8_t plc_local_address[6] = PLC_MANUAL_ADDRESS_DEFAULT;
static const uint8_t plc_master_address[6] = {0x09, 0x00, 0x00, 0x00, 0x00, 0x00};

#ifdef _PLC_SLAVE_

uint8_t addr = 0x01;

static uint8_t PLC_ReadAddressFromDipSwitch(void)
{
    uint8_t temp[4];
    temp[0] = HAL_GPIO_ReadPin(MYADDRESSBIT0PORT, MYADDRESSBIT0PIN);
    temp[1] = HAL_GPIO_ReadPin(MYADDRESSBIT1PORT, MYADDRESSBIT1PIN);
    temp[2] = HAL_GPIO_ReadPin(MYADDRESSBIT2PORT, MYADDRESSBIT2PIN);
    temp[3] = HAL_GPIO_ReadPin(MYADDRESSBIT3PORT, MYADDRESSBIT3PIN);
    return (uint8_t)(temp[3] + temp[2] * 2 + temp[1] * 4 + temp[0] * 8);
}

static void PLC_SetLocalAddressFromDipSwitch(void)
{
    memset(plc_local_address, 0, sizeof(plc_local_address));
    plc_local_address[0] = PLC_ReadAddressFromDipSwitch();
}

static uint8_t PLC_IsAddressMatch(const uint8_t *rx_address)
{
    if (memcmp(rx_address, plc_local_address, sizeof(plc_local_address)) == 0)
    {
        return 1;
    }

    if (rx_address[0] == 0xAA)
    {
        uint8_t is_broadcast = 1;
        for (uint8_t i = 1; i < sizeof(plc_local_address); i++)
        {
            if (rx_address[i] != 0x00)
            {
                is_broadcast = 0;
                break;
            }
        }
        return is_broadcast;
    }

    return 0;
}

void PLC645Init(void)
{
#if PLC_ADDRESS_SOURCE_CODE
    memcpy(plc_local_address, (uint8_t[6])PLC_MANUAL_ADDRESS_DEFAULT, sizeof(plc_local_address));
#else
    PLC_SetLocalAddressFromDipSwitch();
#endif
    MYADDRESS = plc_local_address[0];
    HAL_UARTEx_ReceiveToIdle_DMA(&PLChuart, hPLC645.rx_buf, sizeof(hPLC645.rx_buf));
}
#endif

#ifdef _PLC_MASTER_

#include "485.h"
#include "DLT645.h"

S485_Data_t S485_Data;
#define Quantity_Of_Slaves 3
uint8_t currentSlave = 0;
uint8_t questcent = 0;

uint16_t dataOfSlave[Quantity_Of_Slaves][6];
void PLC645Init(void)
{
    HAL_UARTEx_ReceiveToIdle_DMA(&PLChuart, hPLC645.rx_buf, sizeof(hPLC645.rx_buf));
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
    for(int i = 0; i < 4; i++){hPLC645.resp_buf[i] = 0xFE;}
    //起始符
    hPLC645.resp_buf[4] = 0x68;
    //从站地址
    memcpy(&hPLC645.resp_buf[5], plc_local_address, sizeof(plc_local_address));

    hPLC645.resp_buf[11] = 0X68;
    //功能码
    hPLC645.resp_buf[12] = ANSWERADDR;
    //数据域长度
    hPLC645.resp_buf[13] = 6;
    //数据域
    for(int i = 0; i < 6; i++){hPLC645.resp_buf[14 + i] = plc_local_address[i] + 0x33;}
    //校验码
    hPLC645.resp_buf[14 + 6] = PLC_Generate_CRC8(hPLC645.resp_buf, 16 + 6);
    //结束符
    hPLC645.resp_buf[15 + 6] = 0x16;
    HAL_UART_Transmit_DMA(&PLChuart, hPLC645.resp_buf, 22);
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
void PLC645_CreatReadDataFrame(void)
{
    PLC_status_data.InputVoltage = powerData.inputVoltage;
    PLC_status_data.OutputVoltage = powerData.outputVoltage;
    PLC_status_data.InputCurrent = powerData.inputCurrent;
    PLC_status_data.OutputCurrent = powerData.outputCurrent;
    PLC_status_data.Temperature = powerData.temperature;
    PLC_status_data.ErrorCode = errorState.error_code;
    uint8_t tempdata[19];
    memcpy(tempdata, plc_local_address, sizeof(plc_local_address));
    tempdata[6] = mes_count;
    *(uint16_t*)(tempdata + 7) = (uint16_t)(PLC_status_data.InputVoltage * 1000);
    *(uint16_t*)(tempdata + 9) = (uint16_t)(PLC_status_data.OutputVoltage * 1000);
    *(uint16_t*)(tempdata + 11) = (uint16_t)(PLC_status_data.InputCurrent * 1000);
    *(uint16_t*)(tempdata + 13) = (uint16_t)(PLC_status_data.OutputCurrent * 1000);
    *(uint16_t*)(tempdata + 15) = (uint16_t)(PLC_status_data.Temperature * 100);
    *(uint16_t*)(tempdata + 17) = PLC_status_data.ErrorCode;
    hPLC645.tx_length = sizeof(tempdata);

    PLC_Creat645Frame(plc_master_address,TRANSPARENTTRANSMISSON,hPLC645.tx_length,tempdata);
    hPLC645.tx_length += 16;
}
void PLC645TransparentTranReso(const uint8_t startIndex)
{

#ifdef DEBUG_TEST
    COM_printf("TransparentTranReso\r\n");
#endif
    PLC_DataSub33H(hPLC645.rx_buf + startIndex + DataAddrOffset, hPLC645.rx_buf[startIndex + DataLengthOffset]);
    switch (hPLC645.rx_buf[startIndex + DataFuncCodeOffset])
    {
        case MASTERREAD:
            PLC645_CreatReadDataFrame();
            HAL_UART_Transmit_DMA(&PLChuart, hPLC645.tx_buf, hPLC645.tx_length);
            mes_count++;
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
    if(!PLC_IsAddressMatch(&hPLC645.rx_buf[startIndex + 1]))
        return;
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
    uint8_t tempdata=MASTERREAD;
    uint8_t target_address[6] = {SlaveAddress, 0x00, 0x00, 0x00, 0x00, 0x00};
    PLC_Creat645Frame(target_address,TRANSPARENTTRANSMISSON,1,&tempdata);
    HAL_UART_Transmit_DMA(&PLChuart, hPLC645.tx_buf, 16+1);
}

void PLC645TransparentTranReso(const uint8_t startIndex)
{
#ifdef DEBUG_TEST
    COM_printf("TransparentTranReso\r\n");
#endif
    PLC_DataSub33H(hPLC645.rx_buf + startIndex + DataAddrOffset, hPLC645.rx_buf[startIndex + DataLengthOffset]);
    for(uint8_t i = 0; i < hPLC645.rx_buf[startIndex + DataLengthOffset]; i++)
    {
        ((uint8_t *)dataOfSlave[currentSlave])[i] = hPLC645.rx_buf[startIndex + DataAddrOffset + i];
    }
    if(dataOfSlave[currentSlave][5] == NONE_FAULT)
    {S485_Data.type = LC_SubEleProperties;}
    else{S485_Data.type = LC_ErrorEvents;}
    S485_Data.subDeviceElectricMessage.id = currentSlave + 1;
    S485_Data.subDeviceElectricMessage.I1 = dataOfSlave[currentSlave][0]/1000.f;
    S485_Data.subDeviceElectricMessage.I2 = dataOfSlave[currentSlave][1]/1000.f;
    S485_Data.subDeviceElectricMessage.U1 = dataOfSlave[currentSlave][2]/1000.f;
    S485_Data.subDeviceElectricMessage.U2 = dataOfSlave[currentSlave][3]/1000.f;
    S485_Data.subDeviceElectricMessage.temperature = dataOfSlave[currentSlave][4]/100.f;
    S485_Data.errorCode = (uint8_t)dataOfSlave[currentSlave][5];
    S485_Transmit((uint8_t*)&S485_Data,sizeof(S485_Data));
    currentSlave ++;
    currentSlave %= Quantity_Of_Slaves;
    questcent = 0;
    if(currentSlave == 1)
    {
        HAL_Delay(500);
        DLT645ReadData(0x01, READCURRENT);
        HAL_Delay(500);
        DLT645ReadData(0x01, READVOLTAGE);
        HAL_Delay(500);
        DLT645ReadData(0x01, READPOWER);
        HAL_Delay(500);
        DLT645ReadData(0x01, READTOTALENERGY);
        HAL_Delay(500);
        S485_Data.type = LC_MainEleProperties;
        S485_Transmit((uint8_t*)&S485_Data,sizeof(S485_Data));;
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
        questcent++;
        PLCMasterReadData(currentSlave+1);
        if(questcent >=5)
        {
            questcent = 0;
            currentSlave = 0;
        }
    }
}

#endif

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if(huart->Instance == PLCUSART)
    {
        hPLC645.rx_length = Size;
        PLC645Reso();
        memset(hPLC645.rx_buf, 0, sizeof(hPLC645.rx_buf));
        HAL_UARTEx_ReceiveToIdle_DMA(&PLChuart, hPLC645.rx_buf, sizeof(hPLC645.rx_buf));
    }
}
