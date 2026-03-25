//
// Created by 24976 on 2025/4/4.
//

#ifndef MPPT3_0_PID_H
#define MPPT3_0_PID_H

typedef enum {
    PID_POSITION = 0,   // 你原来的
    PID_INCREMENTAL     // 增量式（带 Out_1）
} PID_Mode;

//定义PID计算用到的结构体类型
typedef struct
{
    float Ref; //输入：系统待调节量的给定值
    float Fdb; //输入：系统待调节量的反馈值

    //PID控制器部分
    float Kp;  //参数：比例系数
    float Ki;//参数：积分系数
    float Kd;  //参数：微分系数

    float T;   //参数：离散化系统的采样周期

    float a0;  //变量：a0
    float a1;  //变量: a1
    float a2;  //变量: a2

    float Err; //变量：当前的偏差e(k)
    float Err_1; //历史：前一步的偏差e(k-1)
    float Err_2;      //历史：前前一步的偏差e(k-2)

    float Out; //输出：PID控制器的输出u(k)
    float Out_1;      //历史：PID控制器前一步的输出u(k-1)
    float OutMax; //参数：PID控制器的最大输出
    float OutMin; //参数：PID控制器的最小输出

    void (*calc)(); //函数指针：指向PID计算函数
    PID_Mode mode;

}PID;



//定义PID控制器的初始值
#define PID_DEFAULTS {0,0, \
                      0,0,0, \
                      0.0002, \
                      0,0,0, \
                      0,0,0, \
                      0,0,0,0, \
                      (void (*)(unsigned long))pid_calc} //加与不加强制类型转换都没影响

//条件编译的判别条件
#define PID_DEBUG 1
//#define PID_DEBUG 0
//函数声明
void pid_calc(PID *p);



#endif //MPPT3_0_PID_H
