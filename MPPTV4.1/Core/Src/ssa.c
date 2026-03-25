//
// Created by 24976 on 2025/12/29.
//

#include "ssa.h"
#include "com.h"  // 用于调试输出

SSA_Algorithm g_ssa;
static uint32_t ssa_seed = 12345;

// 伪随机数
static float ssa_random(void) {
    ssa_seed = (ssa_seed * 1103515245 + 12345) & 0x7fffffff;
    return (float)ssa_seed / 2147483647.0f;
}

// Levy 飞行步长生成 (Beta=1.5)
static float SSA_LevyFlight(void) {
    float sigma_u = 0.6966f; // 预计算值

    float r1 = ssa_random(); if(r1 < 1e-6f) r1 = 1e-6f;
    float r2 = ssa_random();

    // Box-Muller 生成正态分布
    float u = sqrtf(-2.0f * logf(r1)) * cosf(2.0f * 3.14159f * r2) * sigma_u;

    float r3 = ssa_random(); if(r3 < 1e-6f) r3 = 1e-6f;
    float r4 = ssa_random();
    float v = sqrtf(-2.0f * logf(r3)) * cosf(2.0f * 3.14159f * r4);

    // 计算步长
    return (u / powf(fabsf(v), 0.6667f)) * 0.05f; // 系数0.05防止步子太大
}

void SSA_Init(SSA_Algorithm* ssa) {
    if (ssa == NULL) return;

    ssa->active_N = SSA_N_MAX; // 初始使用最大粒子数

    // 均匀初始化粒子
    float range = SSA_XMAX - SSA_XMIN;
    float step = (ssa->active_N > 1) ? (range / (ssa->active_N - 1)) : 0.0f;

    for (uint8_t i = 0; i < SSA_N_MAX; i++) {
        ssa->P[i] = SSA_XMAX - (step * i); // 从高占空比向低扫描（安全）
        ssa->Fitness[i] = 0.0f;
    }

    ssa->dcurrent = ssa->P[0];
    ssa->FoodPosition = ssa->P[0];
    ssa->FoodFitness = 0.0f;

    ssa->u = 0;
    ssa->t = 1;
    ssa->state = SSA_IDLE;
    ssa->initialized = 1;
    ssa->current_mode = 0; // Duty Mode

    COM_printf("[SSA Init] Method:%s, Particles:%d\r\n",
               (ssa->method == SSA_METHOD_IMPROVED) ? "Improved(Levy+Dyn)" : "Basic",
               ssa->active_N);
}

void SSA_Reset(SSA_Algorithm* ssa) {
    ssa->state = SSA_IDLE;
    SSA_Init(ssa);
}

void SSA_SetMethod(SSA_Algorithm* ssa, uint8_t method) {
    if(ssa) ssa->method = method;
}

void SSA_SwitchToDutyMode(SSA_Algorithm* ssa) {
    SSA_Reset(ssa); // 本身就是默认 Duty 模式
}

// 核心运行函数 (只保留 Duty)
float SSA_Run_Duty(SSA_Algorithm* ssa, float Vpv, float Ipv) {
    if (ssa == NULL) return 0.625f; // 安全值
    if (!ssa->initialized) SSA_Init(ssa);

    float power = Vpv * Ipv;

    switch (ssa->state) {
        case SSA_IDLE:
            ssa->u = 0;
            ssa->FoodFitness = 0.0f;
            ssa->t = 1;
            ssa->active_N = SSA_N_MAX; // 重置粒子数
            ssa->state = SSA_SET_POINT;
            break;

        case SSA_SET_POINT:
            ssa->dcurrent = ssa->P[ssa->u];
            COM_printf("[SSA] T:%d/%d P:%d/%d D:%.3f\r\n",
                       ssa->t, SSA_T, ssa->u+1, ssa->active_N, ssa->dcurrent);
            ssa->settle_cnt = 0;
            ssa->state = SSA_WAIT_STABLE;
            break;

        case SSA_WAIT_STABLE:
            if (++ssa->settle_cnt >= SSA_SETTLE_TIME) {
                ssa->p_sum = 0.0f;
                ssa->p_cnt = 0;
                ssa->state = SSA_EVAL_FIT;
            }
            break;

        case SSA_EVAL_FIT:
            ssa->p_sum += power;
            ssa->p_cnt++;
            if (ssa->p_cnt >= SSA_AVG_NUM) {
                float fit = ssa->p_sum / SSA_AVG_NUM;
                ssa->Fitness[ssa->u] = fit;

                if (fit > ssa->FoodFitness) {
                    ssa->FoodFitness = fit;
                    ssa->FoodPosition = ssa->P[ssa->u];
                    COM_printf("   -> New Best: %.2fW @ %.3f\r\n", fit, ssa->FoodPosition);
                }

                ssa->u++;
                // 使用 active_N 来判断是否跑完本代
                if (ssa->u < ssa->active_N) {
                    ssa->state = SSA_SET_POINT;
                } else {
                    ssa->state = SSA_UPDATE;
                }
            }
            break;

        case SSA_UPDATE: {
            // === 1. 动态种群逻辑 (仅改进版) ===
            if (ssa->method == SSA_METHOD_IMPROVED) {
                // 如果迭代过半，减少粒子数以加快收敛
                if (ssa->t == (SSA_T / 2)) {
                    ssa->active_N = SSA_N_MIN;
                    COM_printf("   [Dynamic] Reducing particles to %d!\r\n", ssa->active_N);
                }
            }

            float c1 = 2.0f * expf(-powf(4.0f * ssa->t / SSA_T, 2));
            uint8_t leader_cnt = (ssa->active_N < 2) ? 1 : (ssa->active_N / 2);

            // === 2. 粒子位置更新 ===
            if (ssa->method == SSA_METHOD_IMPROVED) {
                // --- 改进版：Levy 飞行 ---
                for (uint8_t i = 0; i < leader_cnt; i++) {
                    float levy = SSA_LevyFlight();
                    float c2 = ssa_random();
                    // 引入 Levy 扰动
                    if(c2 < 0.5f) ssa->P[i] = ssa->FoodPosition + c1*(SSA_XMAX-SSA_XMIN)*levy;
                    else          ssa->P[i] = ssa->FoodPosition - c1*(SSA_XMAX-SSA_XMIN)*levy;
                }
                // 跟随者：向全局最优收缩
                for (uint8_t i = leader_cnt; i < ssa->active_N; i++) {
                    float w = 0.5f * (1.0f - (float)ssa->t/SSA_T); // 权重随迭代衰减
                    // 混合上一次位置和全局最优位置
                    float prev_pos = (i==0) ? ssa->P[i] : ssa->P[i-1];
                    ssa->P[i] = w*prev_pos + (1.0f-w)*ssa->FoodPosition;
                }
            }
            else {
                // --- 基础版 ---
                for (uint8_t i = 0; i < leader_cnt; i++) {
                    float c2 = ssa_random();
                    float c3 = ssa_random();
                    if (c3 < 0.5f) ssa->P[i] = ssa->FoodPosition + c1*(SSA_XMAX-SSA_XMIN)*c2;
                    else           ssa->P[i] = ssa->FoodPosition - c1*(SSA_XMAX-SSA_XMIN)*c2;
                }
                for (uint8_t i = leader_cnt; i < ssa->active_N; i++) {
                    float prev_pos = (i==0) ? ssa->P[i] : ssa->P[i-1];
                    ssa->P[i] = 0.5f * (ssa->P[i] + prev_pos);
                }
            }

            // === 3. 边界限制 ===
            for (uint8_t i = 0; i < ssa->active_N; i++) {
                if (ssa->P[i] > SSA_XMAX) ssa->P[i] = SSA_XMAX;
                if (ssa->P[i] < SSA_XMIN) ssa->P[i] = SSA_XMIN;
            }

            ssa->t++;
            if (ssa->t > SSA_T) {
                ssa->dcurrent = ssa->FoodPosition; // 锁定
                ssa->state = SSA_FINISHED;
                COM_printf("--- Finished. Locked @ %.3f (P=%.2fW) ---\r\n",
                           ssa->dcurrent, ssa->FoodFitness);
            } else {
                ssa->u = 0;
                ssa->state = SSA_SET_POINT;
            }
            break;
        }

        case SSA_FINISHED:
            return ssa->FoodPosition;

        default:
            ssa->state = SSA_IDLE;
            break;
    }

    return ssa->dcurrent;
}