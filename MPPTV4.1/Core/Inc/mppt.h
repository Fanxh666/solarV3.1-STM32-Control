    //
    // Created by 24976 on 2024/7/21.
    //

    #ifndef MPPT_MPPT_H
    #define MPPT_MPPT_H

    #include "stm32f1xx_hal.h"
    #include "main.h"
    #include "mppt.h"
    #include "dcdc.h"
    #include "adc.h"
    #include "com.h"
    #include "ssa.h"
    #include "MPPT_FNC.h"

    #define MAX_DUTY_STEP 0.002f  // 单次最大步长限制
    #define NO_LOAD_VOLTAGE 48.0f
    #define BOOST_DUTYINIT 0.8f
    #define BOOST_MAXDUTY 0.95f
    #define BOOST_MINDUTY 0.3f
    #define MAX_INPUT_CURRENT 20.0f
    #define MAX_OUTPUT_CURRENT 20.0f
    #define MAX_INPUT_VOLTAGE 60.1f
    #define MAX_OUTPUT_VOLTAGE 57.5f
    #define MIN_OUTPUT_VOLTAGE 25.0f
    #define MAX_INPUT_VOLTAGE_PID 0.88f*NO_LOAD_VOLTAGE
    #define OUTPUT_RECOVER_VOLTAGE 57.0f
    #define MAX_INPUT_POWER  650.0f
    #define MAX_OUTPUT_POWER 600.0f
    #define MAX_TEMPERATURE 90.0f
    #define MIN_INPUT_VOLTAGE 20.0f
    #define PID_VOLTAGE_ERROR 0.2f
    #define EPSILON 5.0f
    #define MIN_RECOVERY_TIME_MS  5000  // 故障后至少等待5秒再尝试恢复
    #define REC_CONDITION (nowdata.inputVoltage < MAX_INPUT_VOLTAGE*0.9)&&(nowdata.inputCurrent < 0.8*MAX_INPUT_CURRENT)&&(nowdata.temperature < MAX_TEMPERATURE - 5.0f)

    // 调试启动开关: 烧录前改这里
    // 0 = 按原有逻辑启动
    // 1 = 上电后直接进入输出稳压模式
    #define DEBUG_FORCE_CV_MODE_AT_BOOT 1
    #define DEBUG_FORCE_CV_TARGET_VOLTAGE 48.2f
    #define CV_MIN_INPUT_VOLTAGE_RATIO_OFF 0.30f
    #define CV_MIN_INPUT_VOLTAGE_RATIO_ON  0.32f

    #define NONE_FAULT 0x00
    #define FAULT_OV_INPUT_CURRENT   0x01
    #define FAULT_OV_INPUT_VOLTAGE   0x02
    #define FAULT_OV_OUTPUT_CURRENT   0x03
    #define FAULT_OV_OUTPUT_VOLTAGE   0x04
    #define FAULT_LOW_VOLTAGE  0x05
    #define FAULT_OV_TEMP      0x06
    #define FAULT_REVERSE_CURRENT 0x07

    extern TIM_HandleTypeDef htim5;
    extern TIM_HandleTypeDef htim6;
    extern TIM_HandleTypeDef htim7;


    enum PV_STATE{
        PV_STANDBY      = 0x01,    // 待机模式：系统上电初始化完成，未启动能量转换
        STABLE_VOLTAGE_MODE     = 0x02,    // 稳压输出模式
        LIMIT_CURRENT_MODE   =0x03,
        PV_MPPT_TRACK   = 0x04,    // MPPT追踪模式
        PV_FAULT        = 0x05,    // 故障状态
    };
    typedef struct {
        uint8_t error_code;    // 错误码（过流/过压/过温等）
        uint32_t trigger_time; // 故障触发时间戳
        //bool auto_recovery_en; // 是否允许自动恢复
    } ErrorStatus_t;

    typedef struct {
        float targetVoltage;       // 目标输出电压
        uint8_t manualModeEnable;  // 手动模式使能
        uint8_t mpptModeEnable;    // MPPT模式使能
        float softRef;             // 软启动参考电压
    } ControlSetting;

    extern ControlSetting ctrlSetting;
    extern enum PV_STATE pv_state;
    extern ErrorStatus_t errorState;

    extern uint8_t MpptSSAEnable;      // 在 mppt.c 中定义
    extern uint8_t MpptControlMode;    // 在 mppt.c 中定义
    extern SSA_Algorithm ssaAlgo;      // 在 mppt.c 中定义

    #define T0 0.002

    typedef enum {
        CTRL_NORMAL = 0,     // 正常控制（默认）
        CTRL_VIN_PI_TEST     // 仅 Vin PI 闭环测试
    } CtrlDebugMode;

    extern volatile CtrlDebugMode ctrlDebugMode;

    uint8_t control_init();
    void PidInit();
    void MPPT_PHO();
    void MPPT_INCC();
    void PID_Control(float Vout_actual,float Vset);
    void maincontrol1();
    void clearMPPTdata();
    void error_ctrTimeRec();
    void errorHandle();

    void CTRL_SetVoltage(float voltage);
    void CTRL_SetMode(uint8_t mode);
    void CTRL_PrintStatus(void);
    void MPPT_SwitchAlgorithm(uint8_t algorithm);
    float PNO_Run_Duty(float V, float I);
    void PNO_Duty_Init();
    #endif //MPPT_MPPT_H
