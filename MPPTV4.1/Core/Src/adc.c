#include "adc.h"
#include "mppt.h"
#include "dcdc.h" // 必须包含，用于调用 setDCclose

extern ADC_HandleTypeDef hadc1;
uint8_t errorcnt=0;
// DMA 原始数据缓冲区
//uint16_t ADC_DMA_Buffer[ANALOG_CHANNELS] = {0};
uint16_t ADC_DMA_Buffer[ADC_SAMPLE_COUNT * ANALOG_CHANNELS] = {0};
// 全局结构体
PowerData powerData = {0};
uint8_t System_Calibrated = 0;

// 静态内部变量：存储零点偏移电压
static float offset_volt_out_curr = 2.50f; // 默认理论值
static float offset_volt_in_curr  = 2.50f;

// --- 内部函数：一阶低通滤波 ---
// optimization: alpha 作为常数传入，编译器会自动优化
static inline float LPF(float old_val, float new_val, float alpha) {
    return old_val * (1.0f - alpha) + new_val * alpha;
}

// --- 内部函数：计算 MCU 温度 ---
static inline float calc_mcu_temp(float v_sense) {
    // F103 Typical: (1.43 - V) / 0.0043 + 25
    return (1.43f - v_sense) / 0.0043f + 25.0f;
}

// --- 1. ADC 初始化 ---
void ADC_Init(void) {
    // 1. 硬件校准 (F103 必须)
    HAL_ADCEx_Calibration_Start(&hadc1);

    // 2. 启动 DMA 循环传输
    //HAL_ADC_Start_DMA(&hadc1, (uint32_t*)ADC_DMA_Buffer, ANALOG_CHANNELS);
    // [注意] 长度参数要乘以采样次数
    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)ADC_DMA_Buffer, ADC_SAMPLE_COUNT * ANALOG_CHANNELS);

    // 3. 标记未校准，等待 main 中调用 ADC_Calibrate_Offsets
    System_Calibrated = 1;
}

// --- 2. [改进] 安全的零点校准函数 ---
// 必须在 PWM 关闭的状态下调用！建议在 main() 初始化部分调用。
void ADC_Calibrate_Offsets(void) {

//    // Step 1: 强制关闭功率级，确保安全
//    setDCclose();
//
//    // Step 2: 延时等待电感电流衰减 (200ms)
//    HAL_Delay(200);
//
//    uint32_t sum_curr_out = 0;
//    uint32_t sum_curr_in = 0;
//    const uint8_t SAMPLE_COUNT = 100; // 采样 100 次求平均
//
//    // Step 3: 循环采样并累加
//    for(int i = 0; i < SAMPLE_COUNT; i++) {
//        sum_curr_out += ADC_DMA_Buffer[0]; // 假设 Rank1=输出电流
//        sum_curr_in  += ADC_DMA_Buffer[1]; // 假设 Rank2=输入电流
//        HAL_Delay(2); // 间隔 2ms，总耗时 200ms
//    }
//
//    // Step 4: 计算平均 ADC 值
//    float avg_adc_out = (float)sum_curr_out / SAMPLE_COUNT;
//    float avg_adc_in  = (float)sum_curr_in  / SAMPLE_COUNT;
//
//    // Step 5: 转换为电压并保存为零点
//    // V_pin = ADC * (3.3/4096)
//    // V_sensor = V_pin * HW_RESTORE (1.5倍)
//    offset_volt_out_curr = avg_adc_out * ADC_TO_VOLT_COEFF * CURR_HW_RESTORE;
//    offset_volt_in_curr  = avg_adc_in  * ADC_TO_VOLT_COEFF * CURR_HW_RESTORE;

    // Step 6: 标记系统已校准
    System_Calibrated = 1;
}

// 辅助函数：去极值平均 (Trimmed Mean)
// 输入：通道索引 (0~4)，输出：该通道的去极值平均ADC原始值
static float Get_Trimmed_Mean(uint8_t channel_idx) {
    uint32_t sum = 0;
    uint16_t min = 0xFFFF;
    uint16_t max = 0;

    // 遍历缓冲区的 5 组数据
    for (int i = 0; i < ADC_SAMPLE_COUNT; i++) {
        // DMA 数据排列是：[CH0, CH1, CH2, CH3, CH4, CH0, CH1...]
        uint16_t val = ADC_DMA_Buffer[i * ANALOG_CHANNELS + channel_idx];

        sum += val;
        if (val > max) max = val;
        if (val < min) min = val;
    }

    // 去掉最大值和最小值，求剩余 3 个数的平均值
    // 优化：(Sum - Max - Min) * (1/3)
    // 1.0f / 3.0f = 0.333333f
    return (float)(sum - max - min) * 0.333333f;
}

// --- 3. [改进] 高速采样更新任务 ---
// 建议 1ms 调用一次
void SEN_UpdateData(void) {

    // --- 1. 获取去极值后的 ADC 原始值 (抗干扰第一道防线) ---
    float raw_i_out = Get_Trimmed_Mean(0); // 假设 Rank1
    float raw_i_in  = Get_Trimmed_Mean(1); // 假设 Rank2
    float raw_v_in  = Get_Trimmed_Mean(2); // 假设 Rank3
    float raw_v_out = Get_Trimmed_Mean(3); // 假设 Rank4
    float raw_temp  = Get_Trimmed_Mean(4); // 假设 Rank5

    // --- 2. 转换为物理量 (使用预计算常量) ---
    // 电压处理
    float vin_inst  = raw_v_in  * ADC_TO_VOLT_COEFF * VOLT_RATIO_IN;
    float vout_inst = raw_v_out * ADC_TO_VOLT_COEFF * VOLT_RATIO_OUT;

    // 电流处理 (使用零点偏移)
    float v_sens_out = raw_i_out * ADC_TO_VOLT_COEFF * CURR_HW_RESTORE;
    float i_out_inst = (v_sens_out - offset_volt_out_curr) * ACS712_INV_SENSITIVITY;

    float v_sens_in  = raw_i_in  * ADC_TO_VOLT_COEFF * CURR_HW_RESTORE;
    float i_in_inst  = (v_sens_in  - offset_volt_in_curr) * ACS712_INV_SENSITIVITY;

    // --- 3. LPF 低通滤波 (平滑趋势，第二道防线) ---
    powerData.inputVoltage  = LPF(powerData.inputVoltage,  vin_inst,  LPF_ALPHA_VOLT);
    powerData.outputVoltage = LPF(powerData.outputVoltage, vout_inst, LPF_ALPHA_VOLT);
    powerData.inputCurrent  = LPF(powerData.inputCurrent,  i_in_inst, LPF_ALPHA_CURR);
    powerData.outputCurrent = LPF(powerData.outputCurrent, i_out_inst, LPF_ALPHA_CURR);

    // 温度变化极慢，可以直接用 LPF
    float v_temp_raw = raw_temp * ADC_TO_VOLT_COEFF;
    powerData.temperature = LPF(powerData.temperature, calc_mcu_temp(v_temp_raw), LPF_ALPHA_TEMP);

    // --- 死区处理 (去除底噪) ---
    if(powerData.inputCurrent > -2.15f && powerData.inputCurrent < 0.15f) powerData.inputCurrent = 0.0f;
    if(powerData.outputCurrent > -2.15f && powerData.outputCurrent < 0.15f) powerData.outputCurrent = 0.0f;

    // --- 功率计算 ---
    powerData.inputPower = powerData.inputVoltage * powerData.inputCurrent;

    // --- [重要] 软件快速保护 (硬件 AWD 的补充) ---
    // 放在这里可以在 1ms 内响应
    if(powerData.inputCurrent > 14.0f) { // 绝对硬过流阈值
        setDCclose();
        pv_state = PV_FAULT;
        errorState.error_code = FAULT_OV_INPUT_CURRENT;
    }
    if(powerData.inputVoltage > 62.0f) {
        setDCclose();
        pv_state = PV_FAULT;
        errorState.error_code = FAULT_OV_INPUT_VOLTAGE;
    }
}