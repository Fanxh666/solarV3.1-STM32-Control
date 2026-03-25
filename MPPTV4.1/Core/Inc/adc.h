#ifndef MPPT_ADC_H
#define MPPT_ADC_H

#include "stm32f1xx_hal.h"
#include <math.h>

// --- 1. 核心配置 ---
#define ADC_SAMPLE_COUNT  5   // 每次处理 5 组数据
#define ANALOG_CHANNELS     5        // 通道数量

// --- 2. 硬件参数 & 预计算常量 (F103优化核心) ---
#define ADC_VREF            3.30f    // 建议实测 VREF+ 引脚电压，如 3.295f
#define ADC_RESOLUTION      4096.0f

// [优化] 预计算 ADC 转电压系数: (3.3 / 4096)
#define ADC_TO_VOLT_COEFF   (ADC_VREF / ADC_RESOLUTION)

// --- 3. 采样分压与传感器配置 ---
// 电压采样: 20k + 1k -> 分压比 21.0
// 校准系数: 根据万用表实测值/串口显示值微调
#define VOLT_RATIO_IN       20.97f
#define VOLT_RATIO_OUT      21.0f

// 电流传感器 (ACS712-20A)
// 硬件分压还原: 2/3 分压 -> 乘 1.5
#define CURR_HW_RESTORE     1.50f
#define ACS712_SENSITIVITY  0.10f

// [优化] 预计算电流灵敏度的倒数 (1 / 0.1 = 10.0)
// 将除法变为乘法，STM32F103 跑起来快 10 倍
#define ACS712_INV_SENSITIVITY (1.0f / ACS712_SENSITIVITY)

// --- 4. 滤波系数 (0~1.0) ---
// 系数越小，滤波越强，延迟越大
#define LPF_ALPHA_VOLT      0.30f  // 电压：适中，兼顾 MPPT 速度
#define LPF_ALPHA_CURR      0.15f  // 电流：较强，抑制开关纹波
#define LPF_ALPHA_TEMP      0.05f  // 温度：很强，变化慢

// --- 数据结构 ---
typedef struct {
    float inputVoltage;
    float inputCurrent;
    float outputVoltage;
    float outputCurrent;
    float temperature;
    float inputPower;
} PowerData;

// --- 全局变量 ---
extern PowerData powerData;

//extern uint16_t ADC_DMA_Buffer[ANALOG_CHANNELS];
// [修改] DMA 缓冲区大小变为二维数组的概念：5行 x 5列
extern uint16_t ADC_DMA_Buffer[ADC_SAMPLE_COUNT * ANALOG_CHANNELS];

extern uint8_t System_Calibrated;

// --- 函数声明 ---
void ADC_Init(void);
void ADC_Calibrate_Offsets(void); // [新增] 独立的安全校准函数
void SEN_UpdateData(void);        // 核心采集任务

#endif //MPPT_ADC_H