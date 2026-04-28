//
// Created by 24976 on 2024/7/21.
//

#include "mppt.h"
#include "stdbool.h"
#include "adc.h"
#include "PID.h"
#include "ssa.h"

static uint16_t ssa_tick = 0;
#define SSA_CTRL_PERIOD_MS   20
#define TIM6_PERIOD_US       50
#define SSA_CTRL_DIV  (SSA_CTRL_PERIOD_MS * 1000 / TIM6_PERIOD_US)
// --- 自动重触发参数配置 ---
#define MPPT_RESTART_THRESHOLD  0.15f  // 功率变化阈值 (15%)
#define MPPT_RESTART_DEBOUNCE   100    // 防抖计数 (基于调用频率，假设10ms一次，则约1s确认)
#define MPPT_MIN_POWER_LIMIT    5.0f   // 极低功率下不触发(防止噪声干扰)

volatile CtrlDebugMode ctrlDebugMode = CTRL_NORMAL;


float nowdutyA = 0.0f;
enum PV_STATE pv_state = PV_STANDBY;
ErrorStatus_t errorState = {0};
extern PowerData powerData;

uint8_t MpptSSAEnable = 0;      // 全局变量定义
uint8_t MpptControlMode = 0;    // 全局变量定义
SSA_Algorithm ssaAlgo;          // 全局变量定义

static void PID_ResetState(PID *pid);
static void CTRL_ResetLoops(void);

uint8_t control_init(){
    pv_state = PV_STANDBY;
    //Firstsetboostduty(BOOST_DUTYINIT);
    Firstsetboostduty(0.85f);

    // 初始化P&O算法
    //MPPT_PNO_F_init(&mpptPnoF);
    MPPT_PNO_Duty_Init(&mpptPnoF, nowdutyA); // 使用新的初始化，传入当前占空比

    // 初始化SSA算法（默认设为电流模式）
    SSA_Init(&ssaAlgo);
    //SSA_SwitchToCurrentMode(&ssaAlgo);  // 默认使用电流模式

    // 默认使用P&O算法
    MPPT_SwitchAlgorithm(1);  // P&O算法

    ctrlSetting.softRef = powerData.outputVoltage;
    CTRL_ResetLoops();
    ctrlDebugMode = CTRL_NORMAL;

#if DEBUG_FORCE_CV_MODE_AT_BOOT
    ctrlSetting.targetVoltage = DEBUG_FORCE_CV_TARGET_VOLTAGE;
    ctrlSetting.softRef = powerData.outputVoltage;
    CTRL_SetMode(2);
#endif

    HAL_TIM_Base_Start_IT(&htim6);
    return 1;
}

float Vin_now = 0.0f;    //实时输入电压
float Iin_now = 0.0f;   //实时输入电流
float Pin_now = 0.0f;   //实时输入电压


float softref = 40.0f;
float I_ref = 8.0f;
float Vin_ref = 40.0f;



float V_prev = 0.0f;
float I_prev = 0.0f;
float P_prev = 0.0f;
float V_step = 0.05f;//扰动电压步长
float Vintemp[3]={0};
float Pintemp[3]={0};
float Vin_goal = 0.0f;
uint8_t cnt_step = 0;
float step_size = 0.001f; // 步长调整比例
float delta_D = 0.005f; // 扰动占空比步长
float D_MAX = 0.05f; // 最大扰动占空比步长
float D_MIN = 0.002f;//最小扰动占空比步长
float k_D = 0.0005f;


float k_Iref = 0.02f;
float I_stepmax = 2.0f;
float I_stepmin = 0.1f;
uint16_t mppt_stabletime = 0;
static int8_t direction = 1;



void clearMPPTdata(){
    V_prev = 0.0f;
    I_prev = 0.0f;
    P_prev = 0.0f;
    direction = 1;
    I_ref=8.0f;
}

PowerData nowdata = {0};

static uint32_t control_time = 0;

PID VOUTPI = PID_DEFAULTS; //Vout PI调节器
PID IINPI = PID_DEFAULTS; //Iout PI调节器
PID VINPI = PID_DEFAULTS; //Vin PI调节器

static void PID_ResetState(PID *pid){
    if (pid == NULL) return;

    pid->Err = 0.0f;
    pid->Err_1 = 0.0f;
    pid->Err_2 = 0.0f;
    pid->Out = 0.0f;
    pid->Out_1 = 0.0f;
}

static void CTRL_ResetLoops(void){
    PID_ResetState(&VOUTPI);
    PID_ResetState(&IINPI);
    PID_ResetState(&VINPI);
}


void PidInit(){
    softref = 40.0f;
    VOUTPI.Kp = 0.0008f;
    VOUTPI.Ki = 0.0002f;
    //VOUTPI.Kd = 0.005f;
    VOUTPI.T = T0;

    IINPI.Kp=1.2f;
    IINPI.Ki=20.0f;
    //VOUTPI.Kd = 0.005f;
    IINPI.T=T0;

//    VINPI.Kp=0.03f;
//    VINPI.Ki=3.0f;
//    VINPI.Kd = 0.0f;
//    VINPI.T=0.00045f;
//    VINPI.OutMax =  0.02f;
//    VINPI.OutMin = -0.02f;


    VINPI.Kp = 0.0001f;
    VINPI.Ki = 0.0001f;
    VINPI.T  = 0.00045f;
    VINPI.OutMax =  0.005f;
    VINPI.OutMin = -0.005f;

//    VOUTPI.a0=2.0f;
//    VOUTPI.a1=1.5f;

//    VOUTPI.OutMax=0.95f*(htim5.Init.Period+1);
//    VOUTPI.OutMin=0.7f*(htim5.Init.Period+1);


    VOUTPI.OutMax = 0.01f;
    VOUTPI.OutMin = -0.01f;


    IINPI.OutMax=5.0f;
    IINPI.OutMin=-5.0f;

    VOUTPI.mode = PID_INCREMENTAL;  // 输出稳压 PI
    VINPI.mode = PID_INCREMENTAL;   // 输入电压 PI
    IINPI.mode = PID_POSITION;      // 保持原样
    CTRL_ResetLoops();
}
float VboostRamp = 5.0f;
static uint8_t Ov_sign = 0;
// 在函数外部或静态变量区定义
static float ssa_locked_power = 0.0f;
static uint16_t ssa_restart_cnt = 0;
static uint8_t cv_input_ready = 0;

void maincontrol1(){
    // ================= 1. 基础安全保护 (保持不变) =================
    if(pv_state == PV_FAULT) return;

    if (System_Calibrated == 0) {
        setDCclose();
        pv_state = PV_STANDBY;
        return;
    }

//    if (powerData.inputVoltage < 15.0f) {
//        setDCclose();
//        pv_state = PV_STANDBY;
//        nowdutyA = 0.75f;
//        VINPI.Err = 0;
//        VINPI.Err_1 = 0;
//        VINPI.Err_2 = 0;
//        VINPI.Out = 0;
//        VINPI.Out_1 = 0;
//        return;
//    }

//    if (HAL_GPIO_ReadPin(EN1_GPIO_Port, EN1_Pin) == GPIO_PIN_RESET) {
//        Firstsetboostduty(nowdutyA);
//        COM_printf("System Start! Vin=%.2fV\r\n", powerData.inputVoltage);
//    }

    /* ================== 2. 调试与待机 (保持不变) ================== */
    if (ctrlDebugMode == CTRL_VIN_PI_TEST) {
        if (control_time % 9 == 0) {
            VINPI.Ref = Vin_ref;
            VINPI.Fdb = powerData.inputVoltage;
            VINPI.Err = VINPI.Ref - VINPI.Fdb;
            VINPI.calc(&VINPI);
            //setboostduty(nowdutyA + VINPI.Out);
            setboostduty_safe(nowdutyA + VINPI.Out);
        }
        HAL_TIM_Base_Start_IT(&htim6);
        return;
    }

    if (pv_state == PV_STANDBY) {
        HAL_TIM_Base_Start_IT(&htim6);
        return;
    }

    // ==================== 3. 模式管理 (保持不变) ====================
    if(control_time % 10 == 0){
        if (!ctrlSetting.manualModeEnable){
            if(powerData.inputVoltage < 18.0f) {
                pv_state = PV_STANDBY;
            } else if(powerData.inputVoltage >= 20.0f) {
                if (pv_state != PV_MPPT_TRACK) pv_state = PV_MPPT_TRACK;
            }
            if(powerData.inputCurrent > 15.0f || powerData.inputPower > 650.0f){
                pv_state = LIMIT_CURRENT_MODE;
            }
        }
    }

    if (pv_state == STABLE_VOLTAGE_MODE) {
        if (control_time % 9 == 0) {
            float target_voltage = ctrlSetting.targetVoltage;
            float cv_min_input_voltage_off = target_voltage * CV_MIN_INPUT_VOLTAGE_RATIO_OFF;
            float cv_min_input_voltage_on  = target_voltage * CV_MIN_INPUT_VOLTAGE_RATIO_ON;

            if (cv_input_ready) {
                if (powerData.inputVoltage < cv_min_input_voltage_off) {
                    cv_input_ready = 0;
                }
            } else {
                if (powerData.inputVoltage >= cv_min_input_voltage_on) {
                    cv_input_ready = 1;
                }
            }

            if (!cv_input_ready) {
                setDCclose();
                ctrlSetting.softRef = powerData.outputVoltage;
                CTRL_ResetLoops();
                HAL_TIM_Base_Start_IT(&htim6);
                return;
            }

            if (ctrlSetting.softRef < target_voltage) {
                ctrlSetting.softRef += 0.05f;
                if (ctrlSetting.softRef > target_voltage) {
                    ctrlSetting.softRef = target_voltage;
                }
            } else if (ctrlSetting.softRef > target_voltage) {
                ctrlSetting.softRef -= 0.05f;
                if (ctrlSetting.softRef < target_voltage) {
                    ctrlSetting.softRef = target_voltage;
                }
            }

            VOUTPI.Ref = ctrlSetting.softRef;
            VOUTPI.Fdb = powerData.outputVoltage;
            VOUTPI.Err = VOUTPI.Ref - VOUTPI.Fdb;
            VOUTPI.calc(&VOUTPI);
            setboostduty_safe(nowdutyA - VOUTPI.Out);
        }

        HAL_TIM_Base_Start_IT(&htim6);
        return;
    }

    // ==================== 4. MPPT 算法 ====================
    if (pv_state == PV_MPPT_TRACK) {

        // 模式 0: SSA 占空比控制 (核心算法)
        if (MpptSSAEnable) {
            if (++ssa_tick >= SSA_CTRL_DIV) {
                ssa_tick = 0;

                // 统一调用 SSA_Run_Duty (内部已移除 Vin 逻辑)
                float next_duty = SSA_Run_Duty(&ssaAlgo, powerData.inputVoltage, powerData.inputCurrent);

                // 平滑过渡 (防止电感啸叫)
                Smooth_Transition_To_Duty(next_duty);

                // 自动重触发逻辑 (可选，检查功率突变调用 SSA_Reset)
                // ...
            }
        }
            // 模式 1: P&O (备用)
        else {
            if (control_time % 2000 == 0) {
                // 1. 直接调用封装好的函数
                float next_duty = MPPT_PNO_Duty_Run(&mpptPnoF, powerData.inputVoltage, powerData.inputCurrent);

                // 2. 设置占空比
                setboostduty_safe(next_duty);

                control_time = 0;
            }
        }
    }

    // ==================== 5. PID 控制 (始终运行) ====================
    if(control_time % 9 == 0 && pv_state == PV_MPPT_TRACK){
        // SSA 模式下直接控制占空比，跳过 PID
        if (MpptSSAEnable) {
            // Do Nothing
        }
            // P&O 模式下使用 PID
        else if (MpptControlMode == 1) {
            VINPI.Ref = Vin_ref;
            VINPI.Fdb = powerData.inputVoltage;
            VINPI.Err = VINPI.Ref - VINPI.Fdb;
            VINPI.calc(&VINPI);
            setboostduty_safe(nowdutyA + VINPI.Out);
        }
    }

    HAL_TIM_Base_Start_IT(&htim6);
}

void MPPT_SwitchAlgorithm(uint8_t algorithm) {
    switch(algorithm) {
        case 1:  // P&O
            //MpptControlMode = 1; // 使用 PID
            MpptControlMode = 0;   // 设为 0 (Duty Mode), 不再是 1 (Vin PID)
            MpptSSAEnable = 0;
            PNO_Duty_Init();
            COM_printf("Switched to P&O\r\n");
            break;

        case 2:  // SSA Duty (Basic)
            MpptControlMode = 0; // 直接占空比
            MpptSSAEnable = 1;
            SSA_SetMethod(&ssaAlgo, SSA_METHOD_BASIC);
            SSA_SwitchToDutyMode(&ssaAlgo);
            COM_printf("Switched to SSA Duty (Basic)\r\n");
            break;

        case 3:  // SSA Duty (Improved - Levy + Dynamic)
            MpptControlMode = 0; // 直接占空比
            MpptSSAEnable = 1;
            SSA_SetMethod(&ssaAlgo, SSA_METHOD_IMPROVED);
            SSA_SwitchToDutyMode(&ssaAlgo);
            COM_printf("Switched to SSA Duty (Improved)\r\n");
            break;

        default:
            COM_printf("Unknown Algorithm ID\r\n");
            break;
    }
}

extern  uint8_t errorcnt;
void errorHandle(){
    if(pv_state != PV_FAULT) return;
    //if(HAL_GPIO_ReadPin(EN2_GPIO_Port,EN2_Pin)!=GPIO_PIN_RESET)setDCclose();
    COM_printf("ERROR:%d\r\n",errorState.error_code);
    SEN_UpdateData();
    nowdata.inputVoltage = powerData.inputVoltage;
    nowdata.outputVoltage = powerData.outputVoltage;
    nowdata.inputCurrent = powerData.inputCurrent;
    nowdata.outputCurrent = powerData.outputCurrent;
    nowdata.temperature = powerData.temperature;

    //参数安全
    bool params_safe = false;
    //达到恢复等待时间
    bool time_elapsed = (HAL_GetTick() - errorState.trigger_time)  > MIN_RECOVERY_TIME_MS;

    switch (errorState.error_code) {
        case FAULT_OV_INPUT_CURRENT:
            params_safe = REC_CONDITION;
            break;
        case FAULT_OV_OUTPUT_CURRENT:
            params_safe=REC_CONDITION;
            break;
        case FAULT_OV_INPUT_VOLTAGE:
            params_safe =REC_CONDITION;
            break;
        case FAULT_OV_OUTPUT_VOLTAGE:
            params_safe = REC_CONDITION && (nowdata.outputVoltage < 57.0f);
            break;
        case FAULT_OV_TEMP:
            params_safe = REC_CONDITION;
            break;
        case FAULT_LOW_VOLTAGE:
            params_safe = REC_CONDITION && (nowdata.outputVoltage > 45.5f);
            break;
        case FAULT_REVERSE_CURRENT:
            params_safe = REC_CONDITION;
            break;
    }
    if(params_safe&&time_elapsed){
        errorState.error_code = NONE_FAULT;
        errorcnt = 0;
        COM_printf("recover\r\n");
        control_init();
    }
}

void error_ctrTimeRec(){
    control_time = 0;
    HAL_TIM_Base_Stop_IT(&htim6);
    errorState.trigger_time = HAL_GetTick();

    SSA_Reset(&ssaAlgo);
}

ControlSetting ctrlSetting = {
        .targetVoltage = NO_LOAD_VOLTAGE,  // 默认48V
        .manualModeEnable = 0,             // 默认自动模式
        .mpptModeEnable = 1,               // 默认MPPT模式
        .softRef = 40.0f
};

// 设置电压函数
void CTRL_SetVoltage(float voltage) {
    if (voltage >= 20.0f && voltage <= NO_LOAD_VOLTAGE) {
        ctrlSetting.targetVoltage = voltage;
        if (pv_state != STABLE_VOLTAGE_MODE) {
            ctrlSetting.softRef = voltage;
        }
        COM_printf("Target voltage set to: %.1fV\r\n", voltage);
    } else {
        COM_printf("Error: Voltage out of range (20.0V - %.1fV)\r\n", NO_LOAD_VOLTAGE);
    }
}

// 设置模式函数
void CTRL_SetMode(uint8_t mode) {
    switch(mode) {
        case 0:  // 自动模式
            ctrlSetting.manualModeEnable = 0;
            ctrlSetting.mpptModeEnable = 1;
            CTRL_ResetLoops();
            COM_printf("Mode: AUTO (system decides)\r\n");
            break;
        case 1:  // MPPT模式
            ctrlSetting.manualModeEnable = 1;
            ctrlSetting.mpptModeEnable = 1;
            pv_state = PV_MPPT_TRACK;
            ctrlSetting.softRef = ctrlSetting.targetVoltage;
            CTRL_ResetLoops();
            COM_printf("Mode: FORCED MPPT\r\n");
            break;
        case 2:  // 稳压模式
            ctrlSetting.manualModeEnable = 1;
            ctrlSetting.mpptModeEnable = 0;
            pv_state = STABLE_VOLTAGE_MODE;
            ctrlSetting.softRef = powerData.outputVoltage;
            cv_input_ready = 0;
            CTRL_ResetLoops();
            COM_printf("Mode: FORCED CV (%.1fV)\r\n", ctrlSetting.targetVoltage);
            break;
        case 3:  // 限流模式
            ctrlSetting.manualModeEnable = 1;
            ctrlSetting.mpptModeEnable = 0;
            COM_printf("Mode: FORCED Current Limit\r\n");
            break;
        default:
            COM_printf("Error: Invalid mode\r\n");
            break;
    }
}

// 打印状态函数
void CTRL_PrintStatus(void) {
    COM_printf("=== System Status ===\r\n");
    COM_printf("PV State: ");
    switch(pv_state) {
        case PV_STANDBY: COM_printf("STANDBY\r\n"); break;
        case STABLE_VOLTAGE_MODE: COM_printf("CV MODE\r\n"); break;
        case LIMIT_CURRENT_MODE: COM_printf("CURRENT LIMIT\r\n"); break;
        case PV_MPPT_TRACK: COM_printf("MPPT TRACKING\r\n"); break;
        case PV_FAULT: COM_printf("FAULT\r\n"); break;
    }

    COM_printf("Control Mode: %s\r\n", ctrlSetting.manualModeEnable ? "MANUAL" : "AUTO");

    // 显示当前算法
    if (MpptSSAEnable) {
        if (ssaAlgo.current_mode == 1) {
            COM_printf("Algorithm: SSA (Current Mode)\r\n");
        } else if (ssaAlgo.current_mode == 2) {
            COM_printf("Algorithm: SSA (Vin Mode)\r\n");
        } else {
            COM_printf("Algorithm: SSA (Duty Mode)\r\n");
        }
    } else {
        COM_printf("Algorithm: P&O (Current Mode)\r\n");
    }

    COM_printf("Target Voltage: %.1fV\r\n", ctrlSetting.targetVoltage);
    COM_printf("Current Voltage: %.1fV\r\n", powerData.outputVoltage);
    COM_printf("Current Power: %.1fW\r\n", powerData.inputPower);
    COM_printf("Input Voltage Ref: %.2f V\r\n", Vin_ref);
    COM_printf("Input Voltage:     %.2f V\r\n", powerData.inputVoltage);
    COM_printf("Duty Cycle: %.3f\r\n", nowdutyA);
    COM_printf("=====================\r\n");
}


void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
    if(htim == &htim6)
    {
        HAL_TIM_Base_Stop_IT(&htim6);
        control_time++;
    }

//    if(htim == &htim7){
//    }
}


static float pno_last_power = 0.0f;
static int8_t pno_direction = 1;     // 1: 增加占空比, -1: 减小占空比
#define PNO_DUTY_STEP  0.001f        // 每次扰动的步长 (0.1%)
#define PNO_POWER_HYSTERESIS 0.5f    // 功率滞环 (防止噪声导致的抖动)

// --- 新增：P&O 直接占空比初始化 ---
void PNO_Duty_Init() {
    pno_last_power = 0.0f;
    pno_direction = 1; // 默认先尝试增加占空比
    // dcurrent/nowdutyA 保持当前值，在此基础上扰动
}

// --- 新增：P&O 直接占空比运行函数 ---
float PNO_Run_Duty(float V, float I) {
    float current_power = V * I;

    // 1. 计算功率变化
    float delta_p = current_power - pno_last_power;

    // 2. 扰动逻辑 (爬山法)
    // 只有功率变化超过一定阈值才改变方向，否则保持惯性或由步长决定
    if (fabsf(delta_p) > PNO_POWER_HYSTERESIS) {
        if (delta_p < 0) {
            // 如果功率变小了，说明刚才走错方向了，掉头！
            pno_direction = -pno_direction;
        }
        // 如果功率变大了 (delta_p > 0)，说明走对了，保持 pno_direction 不变，继续走
    }

    // 3. 计算新的占空比
    float next_duty = nowdutyA + (pno_direction * PNO_DUTY_STEP);

    // 4. 边界安全限制
    if (next_duty > BOOST_MAXDUTY) {
        next_duty = BOOST_MAXDUTY;
        pno_direction = -1; // 撞顶了，下次强制往下
    }
    else if (next_duty < BOOST_MINDUTY) {
        next_duty = BOOST_MINDUTY;
        pno_direction = 1;  // 到底了，下次强制往上
    }

    // 5. 更新历史数据
    pno_last_power = current_power;

    return next_duty;
}


