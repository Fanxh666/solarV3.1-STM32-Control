//
// Created by 24976 on 2024/7/22.
//

#ifndef MPPT_DCDC_H
#define MPPT_DCDC_H

#include "stm32f1xx_hal.h"
#include "main.h"
#include "mppt.h"


uint8_t boostinit();
uint8_t Firstsetboostduty(float duty);
uint8_t setboostduty(float duty);
uint8_t setDCclose();
uint8_t PWM1_set(float duty);
void Smooth_Transition_To_Duty(float target_duty);
uint8_t setboostduty_safe(float target_duty);
#endif //MPPT_DCDC_H
