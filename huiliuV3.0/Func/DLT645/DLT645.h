#ifndef USART_645_H
#define USART_645_H
#include "main.h"

#define SlaveAddr 0x01   //主机地址

//功能码宏定义
#define READDATA 0x11   //读数据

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
//从站响应功能码定义
#define READDATARESPONLY 0x91
#define READDATARESPCONTINUE 0xB1

//索引偏移定义
#define FuncCodeOffset 8
#define DataLengthOffset 9
#define DataAddrOffset 10

#define DLT645_BUF_SIZE 256       // 定义缓冲区大小

//电表数据结构体定义
typedef struct
{
    float voltage;
    float current;
    float power;
    float totalenergy;
} DCENERGYMETER;

typedef enum {
    DLT645_IDLE,
    DLT645_WAITING_RESPONSE,
    DLT645_ERROR
} DLT645State;

typedef enum {
    DLT645_OK,
    DLT645_BUSY,
    DLT645_STATE_TIMEOUT
} DLT645Status;

// 接收状态机
typedef struct {
    uint8_t rx_buf[DLT645_BUF_SIZE];           // DMA接收缓冲区
    uint16_t rx_length;            // 实际接收长度
    uint32_t last_rx_tick;         // 最后接收时间戳


    uint8_t tx_buf[DLT645_BUF_SIZE];    // 主机发送缓冲区
    uint8_t resp_buf[DLT645_BUF_SIZE];  // 主机响应缓冲区
    DLT645State state;                  // 事务状态

    uint8_t retries;                    // 重试次数

} DLT645Handle;

extern DLT645Handle hDLT645;

void DLT645Init(void);
void DLT645Reso(void);
void DLT645ReadData(const uint8_t slaveaddress, const uint8_t datatype);
#endif //USART_645_H
