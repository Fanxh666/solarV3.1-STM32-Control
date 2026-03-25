#ifndef PLC_645_H
#define PLC_645_H
#include "main.h"

/*硬件映射*/
extern UART_HandleTypeDef huart3;
#define PLChuart  huart3
#define PLCUSART  USART3

#define MYADDRESSBIT0PORT GPIOB
#define MYADDRESSBIT0PIN  GPIO_PIN_0
#define MYADDRESSBIT1PORT GPIOB
#define MYADDRESSBIT1PIN  GPIO_PIN_1
#define MYADDRESSBIT2PORT GPIOC
#define MYADDRESSBIT2PIN  GPIO_PIN_6
#define MYADDRESSBIT3PORT GPIOC
#define MYADDRESSBIT3PIN  GPIO_PIN_7

/*参数设置*/
//透明传输主从站选择
#define _PLC_SLAVE_
// #define _PLC_MASTER_

/*
 * 地址来源选择:
 * 1: 直接使用下面定义的 6 字节地址
 * 0: 继续使用拨码开关读取地址
 */
#define PLC_ADDRESS_SOURCE_CODE 1

#define PLC_MANUAL_ADDRESS_BYTE0 0x01
#define PLC_MANUAL_ADDRESS_BYTE1 0x02
#define PLC_MANUAL_ADDRESS_BYTE2 0x00
#define PLC_MANUAL_ADDRESS_BYTE3 0x00
#define PLC_MANUAL_ADDRESS_BYTE4 0x00
#define PLC_MANUAL_ADDRESS_BYTE5 0x01

#define PLC_MANUAL_ADDRESS_DEFAULT \
    { \
        PLC_MANUAL_ADDRESS_BYTE0, \
        PLC_MANUAL_ADDRESS_BYTE1, \
        PLC_MANUAL_ADDRESS_BYTE2, \
        PLC_MANUAL_ADDRESS_BYTE3, \
        PLC_MANUAL_ADDRESS_BYTE4, \
        PLC_MANUAL_ADDRESS_BYTE5 \
    }

#ifdef _PLC_SLAVE_
extern uint8_t addr;
#define MYADDRESS  addr    //本机地址
#endif

#ifdef _PLC_MASTER_

extern TIM_HandleTypeDef htim2;
#define PLC_htim htim2
#define PLC_TIM  TIM2

#define MYADDRESS  0x00    //本机地址
#define SLAVE_4GModule 0x01
#define SLAVE_ELETRIC_METER 0x02
#define LC_SubEleProperties 0x01
#define LC_MainEleProperties 0x02
#define LC_ErrorEvents 0x03

#define NONE_FAULT 0x00
#define FAULT_OV_INPUT_CURRENT   0x01
#define FAULT_OV_INPUT_VOLTAGE   0x02
#define FAULT_OV_OUTPUT_CURRENT   0x03
#define FAULT_OV_OUTPUT_VOLTAGE   0x04
#define FAULT_LOW_VOLTAGE  0x05
#define FAULT_OV_TEMP      0x06

#endif

#define PLC_645_BUF_SIZE 256       // 定义缓冲区大小


/*DLT645-2007协议*/
//主站功能码宏定义
#define READDATA                0x11    //读数据
#define READADDR                0x13    //读地址
//从站响应功能码定义
#define READDATARESPONLY        0x91    //回复数据无后续
#define READDATARESPCONTINUE    0xB1    //回复数据有后续
#define ANSWERADDR              0x93    //回复地址
//透明传输
#define TRANSPARENTTRANSMISSON  0x1C    //透明传输
//读数据数据类型定义
#define READVOLTAGE     0x01  //读电压
#define READCURRENT     0x02  //读电流
#define READPOWER       0x03    //读功率
#define READTOTALENERGY 0x04  //读总电能
//数据标识定义
#define EMETER_VOLTAGE      0x02010100  //电压XXX.X   V
#define EMETER_CURRENT      0x02020100  //电流XXX.XXX A
#define EMETER_POWER        0x02030000  //功率XX.XXXX kW(最高位为符号位)
#define EMETER_TOTALENERGY  0x00010000  //当前正向总有功电能XXXXXX.XX kWh
//索引偏移定义
#define FuncCodeOffset 8
#define DataLengthOffset 9
#define DataAddrOffset 10
#define DataFuncCodeOffset 10
//透传模式数据域自定义指令
#define MASTERREAD 0xFE


// plc645句柄结构体
typedef struct {
    uint8_t rx_buf[PLC_645_BUF_SIZE];           // DMA接收缓冲区
    uint16_t rx_length;            // 实际接收长度

    uint8_t tx_buf[PLC_645_BUF_SIZE];    // 主机发送缓冲区
    uint16_t tx_length;             // 实际发送长度
    uint8_t resp_buf[PLC_645_BUF_SIZE];  // 主机响应缓冲区

} PLC645Handle;

extern PLC645Handle hPLC645;

//定义传输数据结构体
typedef struct
{
    uint8_t SlaveAddress;
    uint8_t mesId;
    float InputVoltage, OutputVoltage, InputCurrent, OutputCurrent, Temperature;
    uint16_t ErrorCode;
} WorkingData_t;

extern WorkingData_t PLC_status_data;

#ifdef _PLC_MASTER_
void PLCMasterReadData(const uint8_t SlaveAddress);
#endif

void PLC645Init(void);
void PLC_Creat645Frame(const uint8_t *TargetAddress, const uint8_t FuncCode, uint8_t datalengtn, const uint8_t *data);
void PLC645_CreatReadDataFrame(void);
#endif //PLC_645_H
