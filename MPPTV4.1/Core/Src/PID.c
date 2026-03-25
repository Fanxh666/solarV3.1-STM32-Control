//
// Created by 24976 on 2025/4/4.
//

#include "PID.h"

void pid_calc(PID *p)
{
    //使用条件编译进行功能切换
#if (PID_DEBUG)
    float a0,a1,a2;
    //计算中间变量a0、a1、a2
    a0 = p->Kp + p->Ki*p->T + p->Kd/p->T;
    a1 = p->Kp + 2*p->Kd/p->T;
    a2 = p->Kd/p->T;
    //计算PID控制器的输出

    if (p->mode == PID_INCREMENTAL)
    {
        // 🔥 你想要的 VIN PI 算法
        p->Out = p->Out_1
                 + a0 * p->Err
                 - a1 * p->Err_1
                 + a2 * p->Err_2;
    }
    else
    {
        // 🔒 保持你原来的所有控制环行为
        p->Out = a0*p->Err
                 - a1*p->Err_1
                 + a2*p->Err_2;
    }

    //p->Out=p->Out_1+a0*p->Err-a1*p->Err_1+a2*p->Err_2;
   // p->Out=a0*p->Err-a1*p->Err_1+a2*p->Err_2;
    //p->Out = p->Kp*(p->Err - p->Err_1) + p->Ki*p->Err ;//+p->Kd*(p->Err-2*p->Err_1+p->Err_2)
#else
    //计算PID控制器的输出
    p->Out=p->Out_1+p->a0*p->Err-p->a1*p->Err_1+p->a2*p->Err_2;
#endif

    //输出限幅
    if(p->Out>p->OutMax)
        p->Out=p->OutMax;
    if(p->Out<p->OutMin)
        p->Out=p->OutMin;

    //为下步计算做准备
    p->Out_1=p->Out;
    p->Err_2=p->Err_1;
    p->Err_1=p->Err;

    if ((p->Out >= p->OutMax && p->Err > 0) ||
        (p->Out <= p->OutMin && p->Err < 0))
    {
        // 积分冻结
        p->Out = p->Out_1;
    }


}