//
// Created by 24976 on 2024/7/22.
//

#include "dcdc.h"

extern float nowdutyA;
uint8_t PWM1_set(float duty){
    if(duty<0||duty>1)  return 0;
    float val = (float)(htim5.Init.Period+1)*duty;
    __HAL_TIM_SET_COMPARE(&htim5,TIM_CHANNEL_4,(uint32_t) roundf(val));
    HAL_TIM_PWM_Start(&htim5,TIM_CHANNEL_4);
    return 1;
}

uint8_t Firstsetboostduty(float duty){
    if (duty > BOOST_MAXDUTY) duty = BOOST_MAXDUTY;  // 最大占空比
    if (duty < BOOST_MINDUTY) duty = BOOST_MINDUTY;  // 最小占空比
    if(PWM1_set(duty)){
        HAL_GPIO_WritePin(EN2_GPIO_Port,EN2_Pin,GPIO_PIN_SET);
        HAL_GPIO_WritePin(EN1_GPIO_Port,EN1_Pin, GPIO_PIN_SET);
        nowdutyA = duty;
        return 1;
    }
    else
        return 0;
}
uint8_t setboostduty(float duty){
    if (duty > BOOST_MAXDUTY) duty = BOOST_MAXDUTY;  // 最大占空比
    if (duty < BOOST_MINDUTY) duty = BOOST_MINDUTY;  // 最小占空比
    float val = (float)(htim5.Init.Period+1)*duty;
    __HAL_TIM_SET_COMPARE(&htim5,TIM_CHANNEL_4,(uint32_t)roundf(val));
    nowdutyA = duty;
    if(HAL_GPIO_ReadPin(EN2_GPIO_Port,EN2_Pin)!=GPIO_PIN_SET){
        HAL_GPIO_WritePin(EN2_GPIO_Port,EN2_Pin,GPIO_PIN_SET);
        HAL_GPIO_WritePin(EN1_GPIO_Port,EN1_Pin, GPIO_PIN_SET);
    }
}

void Smooth_Transition_To_Duty(float target_duty) {
    // 简单的阻塞式实现 (调试用)
    // 每次调节 0.005，间隔 2ms
    float step = 0.005f;

    while (fabsf(nowdutyA - target_duty) > step) {
        if (nowdutyA < target_duty) {
            setboostduty(nowdutyA + step);
        } else {
            setboostduty(nowdutyA - step);
        }
        HAL_Delay(2); // 延时 2ms，给电感电流适应时间
        SEN_UpdateData();
    }
    // 最后精确设置到目标值
    setboostduty(target_duty);
}

// 带缓冲保护的占空比设置函数
uint8_t setboostduty_safe(float target_duty) {
    // 1. 安全限幅 (原有的逻辑)
    if (target_duty > BOOST_MAXDUTY) target_duty = BOOST_MAXDUTY;
    if (target_duty < BOOST_MINDUTY) target_duty = BOOST_MINDUTY;

    // 2. 斜率限制 (新增逻辑)
    // 计算当前值与目标值的差
    float delta = target_duty - nowdutyA;

    // 如果变化量超过最大步长 (例如 0.002)，则限制单次变化幅度
    // 注意：前提是这个函数是被周期性调用的 (例如在 PID 循环中)
    if (fabsf(delta) > MAX_DUTY_STEP) {
        if (delta > 0) {
            target_duty = nowdutyA + MAX_DUTY_STEP;
        } else {
            target_duty = nowdutyA - MAX_DUTY_STEP;
        }
    }

    // 3. 执行硬件设置 (原有的逻辑)
    float val = (float)(htim5.Init.Period + 1) * target_duty;
    __HAL_TIM_SET_COMPARE(&htim5, TIM_CHANNEL_4, (uint32_t)roundf(val));

    // 更新当前占空比记录
    nowdutyA = target_duty;

    // 4. 确保 EN 引脚开启 (原有的逻辑)
    if(HAL_GPIO_ReadPin(EN2_GPIO_Port,EN2_Pin) != GPIO_PIN_SET){
        HAL_GPIO_WritePin(EN2_GPIO_Port,EN2_Pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(EN1_GPIO_Port,EN1_Pin, GPIO_PIN_SET);
    }

    return 1;
}

uint8_t setDCclose(){
    HAL_GPIO_WritePin(EN2_GPIO_Port,EN2_Pin,GPIO_PIN_RESET);
    HAL_GPIO_WritePin(EN1_GPIO_Port,EN1_Pin, GPIO_PIN_RESET);
    HAL_TIM_PWM_Stop(&htim5,TIM_CHANNEL_4);
    PWM1_set(BOOST_DUTYINIT);
    clearMPPTdata();
}

uint8_t boostinit(){
    HAL_GPIO_WritePin(EN1_GPIO_Port,EN1_Pin, GPIO_PIN_RESET);
}