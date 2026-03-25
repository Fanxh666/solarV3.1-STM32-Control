//
// Created by 24976 on 2025/12/29.
//

#ifndef MPPTV4_0_SSA_H
#define MPPTV4_0_SSA_H

#include "stm32f1xx_hal.h"
#include "math.h"
#include "stdlib.h"

#define SSA_N_MAX 5             // 最大粒子数 (初期)
#define SSA_N_MIN 3             // 最小粒子数 (后期收敛用)
//#define SSA_T 10                // 最大迭代次数
#define SSA_T 12                // 最大迭代次数 (稍微增加一点，反正后期跑得快)
#define SSA_XMIN 0.3f           // 粒子下限位置
#define SSA_XMAX 0.8f          // 粒子上限位置

// 重要：基于50μs控制周期的稳定计数设置
#define CONTROL_PERIOD_US 50    // 您的控制周期是50μs
#define PARTICLE_HOLD_TIME_MS 80 // 每个粒子保持80ms（推荐值）
#define SSA_STABLE_COUNT ((PARTICLE_HOLD_TIME_MS * 1000) / CONTROL_PERIOD_US)  // 1600
#define SSA_PERIOD_MS      20     // SSA 慢环周期（10~50ms）
#define SSA_SETTLE_TIME    500     // 等待稳定次数
#define SSA_AVG_NUM        50      // 功率平均点数

// 算法模式
#define SSA_METHOD_BASIC     0  // 基础算法
#define SSA_METHOD_IMPROVED  1  // 改进算法 (Levy + 动态种群)


typedef enum
{
    SSA_IDLE = 0,      // 空闲
    SSA_SET_POINT,     // 设置候选 Vref
    SSA_WAIT_STABLE,   // 等待系统稳定
    SSA_EVAL_FIT,      // 评估适应度
    SSA_UPDATE,         // 更新 SSA 群体
    SSA_FINISHED       // 【新增】完成锁定状态
} SSA_STATE;


typedef struct {
    // 核心变量
    float P[SSA_N_MAX];       // 粒子位置 (占空比)
    float Fitness[SSA_N_MAX]; // 适应度
    float FoodPosition;       // 全局最佳位置
    float FoodFitness;        // 全局最佳适应度

    float dcurrent;           // 当前输出占空比

    // 状态机变量
    SSA_STATE state;
    uint8_t u;                // 当前粒子索引
    uint8_t t;                // 当前迭代代数
    uint8_t initialized;

    // 采样统计
    uint16_t settle_cnt;
    uint16_t p_cnt;
    float p_sum;

    // --- 新增/保留控制字段 ---
    uint8_t method;           // 0=Basic, 1=Improved
    uint8_t active_N;         // 当前活跃的粒子数量 (动态调整)
    uint8_t current_mode;     // 0=Duty Mode (只保留这个模式了)

} SSA_Algorithm;


// 函数声明
void SSA_Init(SSA_Algorithm* ssa);
void SSA_Reset(SSA_Algorithm* ssa);
void SSA_SetMethod(SSA_Algorithm* ssa, uint8_t method);

// 只保留 Duty 相关函数
float SSA_Run_Duty(SSA_Algorithm* ssa, float Vpv, float Ipv);
uint8_t SSA_IsDutyUpdated(SSA_Algorithm* ssa);

// 辅助切换函数
void SSA_SwitchToDutyMode(SSA_Algorithm* ssa);

#endif //MPPTV4_0_SSA_H
