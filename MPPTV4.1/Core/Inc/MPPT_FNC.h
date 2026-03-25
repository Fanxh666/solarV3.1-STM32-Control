//
// Created by 24976 on 2025/4/2.
//

#ifndef MPPT3_0_MPPT_FNC_H
#define MPPT3_0_MPPT_FNC_H
#include "stm32f1xx_hal.h"
#include "main.h"

//*********** Structure Definition ********//
typedef struct {
    float  Ipv;
    float  Vpv;
    float  DeltaPmin;
    float  MaxVolt;
    float  MinVolt;
    float  MaxI;
    float  MinI;
    float  IOut;
    float  IStepsize;
    float  VStepsize;
    float  VmppOut;

    // ====== [新增] 直接占空比控制专用字段 ======
    float  DutyOut;        // 输出的占空比
    float  DutyStep;       // 占空比步长 (例如 0.001)
    int8_t DutyDirection;  // 扰动方向 (+1 或 -1)
    float  PowerHysteresis;// 功率滞环 (防抖动阈值)
    float  LastPower;      // 上一次的功率

    float  DeltaP;
    float  PanelPower;
    float  PanelPower_Prev;
    int16_t mppt_enable;
    int16_t mppt_first;

    float MaxStep;    // 最大允许步长
    float MinStep;    // 最小允许步长
    float StepFactor; // 步长调整灵敏度系数
    // 变步长PNO算法

    int lastdirection;
    float Vpre;
    float DeltaV;

} MPPT_PNO_F;

extern MPPT_PNO_F mpptPnoF;


//*********** Structure Definition ********//
typedef struct {
    float  Ipv;
    float  Vpv;
    float  IpvH;
    float  IpvL;
    float  VpvH;
    float  VpvL;
    float  MaxVolt;
    float  MinVolt;
    float  IStepsize;
    float  VStepsize;
    float  VmppOut;
    float  MaxI;
    float  MinI;
    float  IOut;
    // internal variables
    float  Cond;
    float  IncCond;
    float  DeltaV;
    float  DeltaI;
    float  VpvOld;
    float  IpvOld;
    float  StepFirst;
    int16_t mppt_enable;
    int16_t mppt_first;



} MPPT_INCC_F;

extern MPPT_INCC_F mpptInccF;


void MPPT_PNO_F_init(MPPT_PNO_F *v);
void MPPT_PNO_F_FUNC_I(MPPT_PNO_F *v);
void MPPT_PNO_F_FUNC_V(MPPT_PNO_F *v);
void MPPT_INCC_F_init(MPPT_INCC_F *v);
void MPPT_INCC_F_FUNC_I(MPPT_INCC_F *v);
void MPPT_INCC_F_FUNC_V(MPPT_INCC_F *v);
// 新增函数声明
void MPPT_PNO_Duty_Init(MPPT_PNO_F *v, float start_duty);
float MPPT_PNO_Duty_Run(MPPT_PNO_F *v, float Vin, float Iin);
#endif //MPPT3_0_MPPT_FNC_H
