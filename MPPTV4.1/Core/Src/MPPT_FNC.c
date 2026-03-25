//
// Created by 24976 on 2025/4/2.
//

#include "MPPT_FNC.h"
#include "dcdc.h"
#include "mppt.h"
#include "com.h"

MPPT_PNO_F mpptPnoF;
//extern uint8_t MpptControlMode;// 控制模式：0-无效，1-电压模式，2-电流模式

void MPPT_PNO_F_init(MPPT_PNO_F *v){
    v->Ipv=0.0f;
    v->Vpv=0.0f;
    v->DeltaPmin=0.1f;
    v->MaxVolt=45.0f;
    v->MinVolt=15.0f;
    v->MaxI = 14.1f;
    v->MinI = 1.0f;
    v->IOut = 0.0f;
    v->IStepsize=0.45f;//大功率电流步长
    //v->Stepsize=0.05f;//小功率电流步长
    v->VStepsize = 0.5f;
    v->VmppOut=0.0f;
    v->DeltaP=0.0f;
    v->PanelPower=0.0f;
    v->PanelPower_Prev=0.0f;
    v->mppt_enable=1;
    v->mppt_first=1;
    v->Vpre = 0;
    v->DeltaV =0;
    v->MaxStep = 2.0f;    // 示例值，根据实际系统调整
    v->MinStep = 0.2f;   // 防止步长过小导致停滞
    v->StepFactor = 0.1f; // 步长与功率变化的关联强度
//                          //变步长PNO初始化

}

// --- 初始化函数 ---
void MPPT_PNO_Duty_Init(MPPT_PNO_F *v, float start_duty){
    // 初始化原有字段
    v->Ipv = 0; v->Vpv = 0;

    // 初始化新字段
    v->DutyOut = start_duty;
    v->DutyStep = 0.001f;       // 步长 0.1%
    v->DutyDirection = 1;       // 初始向上
    v->PowerHysteresis = 1.5f;  // 滞环 1.5W (关键抗噪参数)
    v->LastPower = 0.0f;
}

// --- 核心运行函数 (带滞环和方向判断) ---
float MPPT_PNO_Duty_Run(MPPT_PNO_F *v, float Vin, float Iin) {
    float current_power = Vin * Iin;

    // 1. 计算功率变化
    float delta_p = current_power - v->LastPower;

    // 2. 滞环判断 (解决抖动的核心)
    // 只有功率变化幅度超过阈值，才认为是有效变化，否则保持原方向惯性或暂停
    if (fabsf(delta_p) > v->PowerHysteresis) {
        if (delta_p < 0) {
            // 功率变小了，说明刚才的方向错了，掉头
            v->DutyDirection = -v->DutyDirection;
        }
        // 如果功率变大 (delta_p > 0)，方向正确，保持不变
    }

    // 3. 计算下一步占空比
    v->DutyOut += (v->DutyDirection * v->DutyStep);

    // 4. 安全限幅
    if (v->DutyOut > 0.83f) {
        v->DutyOut = 0.83f;
        v->DutyDirection = -1; // 撞顶反弹
    } else if (v->DutyOut < BOOST_MINDUTY) {
        v->DutyOut = BOOST_MINDUTY;
        v->DutyDirection = 1;  // 触底反弹
    }

    // 5. 更新历史功率
    v->LastPower = current_power;

    return v->DutyOut;
}

void MPPT_PNO_F_FUNC_I(MPPT_PNO_F *v)
{
    if (v->Vpv<20)return;
    if (v->mppt_enable==1)
    {
        if (v->mppt_first == 1)
        {
            v->PanelPower=(v->Vpv*v->Ipv);
            v->PanelPower_Prev=v->PanelPower;
            v->VmppOut= 40.0f;
            //v->IOut = v->Ipv + 4.0f;
            v->mppt_first=0;
            v->Vpre = v->Vpv;
            v->lastdirection = 1;
        }
        else
        {
            v->PanelPower=(v->Vpv*v->Ipv);
            v->DeltaP=v->PanelPower - v->PanelPower_Prev;
            v->DeltaV=v->Vpv - v->Vpre;
//            if(v->PanelPower>50&&v->PanelPower<=300) v->IStepsize = 0.3f;
//            if(v->PanelPower>300&&v->PanelPower<=650) v->IStepsize = 0.45f;
////            /* 变步长核心逻辑 */
//            float delta_abs = fabsf(v->DeltaP);
////
////            // 动态计算步长（功率变化越大，步长越大）
//            if(delta_abs > 50) v->StepFactor = 0.1;
//            if(delta_abs <= 50) v->StepFactor = 0.01;
//            float adaptive_step = delta_abs * v->StepFactor;
////
////            // 步长范围约束
//            adaptive_step = (adaptive_step > v->MaxStep) ? v->MaxStep : adaptive_step;
//            adaptive_step = (adaptive_step < v->MinStep) ? v->MinStep : adaptive_step;

            if (v->DeltaP > v->DeltaPmin)
            {
//                if(v->DeltaV>0){
//                    v->IOut = v->Ipv - v->IStepsize;
//                }
//                if(v->DeltaV<=0){
//                    if(v->DeltaP > 50){
//                        v->IOut = v->Ipv + 1.5;
//                    }else v->IOut = v->Ipv + v->IStepsize;
//                }
                v->IOut = v->Ipv - v->IStepsize;

//                if(v->lastdirection > 0 ){
//                    v->IOut = v->Ipv + adaptive_step;//变步长
//
//                }else if(v->lastdirection<0){
//                    v->IOut = v->Ipv - adaptive_step;//变步长
//                }
            }
            else
            {
                if (v->DeltaP < -v->DeltaPmin)
                {
                    v->IStepsize=-v->IStepsize;
                    v->IOut = v->Ipv - v->IStepsize;

//                    if(v->DeltaV > 0){
//                        v->IOut = v->Ipv + v->IStepsize;
//                    }else v->IOut = v->Ipv - v->IStepsize;

//                    if(v->lastdirection > 0 ){
//                        v->IOut = v->Ipv - adaptive_step;//变步长
//                        v->lastdirection = -1;
//                    }else if(v->lastdirection<0){
//                        v->IOut = v->Ipv + adaptive_step;//变步长
//                        v->lastdirection = 1;
//                    }
                }
            }
            v->PanelPower_Prev = v->PanelPower;
        }

        if(v->IOut < v->MinI) v->IOut = v->MinI;
        if(v->IOut > v->MaxI) v->IOut = v->MaxI;
    }
    MpptControlMode = 2;
    //COM_printf("MPPT MODE\r\n");
}

void MPPT_PNO_F_FUNC_V(MPPT_PNO_F *v)
{
    if (v->Vpv<20)return;
    if (v->mppt_enable==1)
    {
        if (v->mppt_first == 1)
        {
            v->VmppOut= v->Vpv+10.0f;
            v->IOut = v->Ipv + 0.5f;
            v->mppt_first=0;
            v->PanelPower=(v->Vpv*v->Ipv);
            v->PanelPower_Prev=v->PanelPower;
        }
        else
        {
            v->PanelPower=(v->Vpv*v->Ipv);
            v->DeltaP=v->PanelPower - v->PanelPower_Prev;

            if (v->DeltaP > v->DeltaPmin)
            {
                v->VmppOut = v->Vpv + v->VStepsize;

            }
            else
            {
                if (v->DeltaP < -v->DeltaPmin)
                {
                    v->VStepsize=-v->VStepsize;
                    v->VmppOut=v->Vpv+v->VStepsize;

                }
            }
            v->PanelPower_Prev = v->PanelPower;
        }
        if(v->VmppOut < v->MinVolt) v->VmppOut = v->MinVolt;
        if(v->VmppOut > v->MaxVolt) v->VmppOut = v->MaxVolt;
        MpptControlMode = 1;
    }
    //COM_printf("MPPT MODE\r\n");
}

//*********** Structure Init Function ****//
MPPT_INCC_F mpptInccF;
void MPPT_INCC_F_init(MPPT_INCC_F *v)
{
    v->Ipv=0.0f;
    v->Vpv=0.0f;
    v->IpvH=0.1f;
    v->IpvL=0.0f;
    v->VpvH=0.1f;
    v->VpvL=0.0f;
    v->MaxVolt=45.0f;
    v->MinVolt=24.0f;
    v->MaxI = 14.5f;
    v->MinI = 1.0f;
    v->IOut=0.0f;
    v->IStepsize=0.5f;
    v->VStepsize=0.2f;
    v->VmppOut=0.0f;
    v->Cond=0.0f;
    v->IncCond=0.0f;
    v->DeltaV=0.0f;
    v->DeltaI=0.0f;
    v->VpvOld=0.0f;
    v->IpvOld=0.0f;
    v->StepFirst=0.5f;
    v->mppt_enable=1;
    v->mppt_first=1;
}

//*********** Function Definition ********//
void MPPT_INCC_F_FUNC_I(MPPT_INCC_F *v)
{
    if (v->mppt_enable==1)
    {	/*MPPT mode enable*/
        if (v->mppt_first == 1)
        {
            v->VmppOut= v->Vpv - v->StepFirst;
            v->IOut = v->Ipv + v->StepFirst;
            v->VpvOld=v->Vpv;
            v->IpvOld=v->Ipv;
            v->mppt_first=0;
        }
        else
        {
            v->DeltaV = v->Vpv-v->VpvOld ; 				/* PV voltage change */
            v->DeltaI = v->Ipv-v->IpvOld ; 				/* PV current change */
	   		if(v->DeltaV <v->VpvH && v->DeltaV >-v->VpvL )  /* Tolerence limits PV Voaltge Variation */
	    	v->DeltaV= 0;
	   		if(v->DeltaI <v->IpvH && v->DeltaI >-v->IpvL )  /* Tolerence limits PV current Variation */
	    	v->DeltaI = 0;
            if(v->DeltaV == 0)    						/* DeltaV=0 */
            {
                if(v->DeltaI !=0 )    					/* dI=0 operating at MPP */
                {
                    if ( v->DeltaI > 0 )  				/* climbing towards MPP */
                    {   //v->VmppOut=v->Vpv+v->Stepsize;  /* Increment Vref */
                        v->IOut = v->Ipv - v->IStepsize; /* change Iref */
                    }
                    else
                    {   //v->VmppOut=v->Vpv-v->Stepsize;  /* Increment Vref */
                        v->IOut = v->Ipv + v->IStepsize; /* change Iref */
                    }
                }
            }
            else
            {
                v->Cond = v->Ipv/(v->Vpv);					/*Cond =-(v->Ipv<<10)/v->Vpv;*/
                v->IncCond = v->DeltaI/(v->DeltaV);			/*IncCond =(DeltaI<<10)/DeltaV;*/
                if (v->IncCond != v->Cond)				/* Operating at MPP */
                {
                    if (v->IncCond > (-v->Cond))			/* left of MPP */
                    {
                        //v->VmppOut=v->Vpv+v->Stepsize;			/* change Vref */
                        v->IOut = v->Ipv - v->IStepsize;         /* change Iref */
                    }
                    else								/* Right of MPP */
                    {
                        //v->VmppOut=v->Vpv-v->Stepsize;			/* change Vref */
                        v->IOut = v->Ipv + v->IStepsize;         /* change Iref */
                    }
                }
            }

            v->VpvOld = v->Vpv;
            v->IpvOld = v->Ipv;
        }
        MpptControlMode = 2;
    }
}

void MPPT_INCC_F_FUNC_V(MPPT_INCC_F *v)
{
    if (v->mppt_enable==1)
    {	/*MPPT mode enable*/
        if (v->mppt_first == 1)
        {
            v->VmppOut= v->Vpv - v->StepFirst;
            v->IOut = v->Ipv + v->StepFirst;
            v->VpvOld=v->Vpv;
            v->IpvOld=v->Ipv;
            v->mppt_first=0;
        }
        else
        {
            v->DeltaV = v->Vpv-v->VpvOld ; 				/* PV voltage change */
            v->DeltaI = v->Ipv-v->IpvOld ; 				/* PV current change */
            if(v->DeltaV <v->VpvH && v->DeltaV >-v->VpvL )  /* Tolerence limits PV Voaltge Variation */
                v->DeltaV= 0;
            if(v->DeltaI <v->IpvH && v->DeltaI >-v->IpvL )  /* Tolerence limits PV current Variation */
                v->DeltaI = 0;
            if(v->DeltaV == 0)    						/* DeltaV=0 */
            {
                if(v->DeltaI !=0 )    					/* dI=0 operating at MPP */
                {
                    if ( v->DeltaI > 0 )  				/* climbing towards MPP */
                    {   v->VmppOut=v->Vpv+v->VStepsize;  /* Increment Vref */
                    }
                    else
                    {   v->VmppOut=v->Vpv-v->VStepsize;  /* Increment Vref */
                    }
                }
            }
            else
            {
                v->Cond = v->Ipv/(v->Vpv);					/*Cond =-(v->Ipv<<10)/v->Vpv;*/
                v->IncCond = v->DeltaI/(v->DeltaV);			/*IncCond =(DeltaI<<10)/DeltaV;*/
                if (v->IncCond != v->Cond)				/* Operating at MPP */
                {
                    if (v->IncCond > (-v->Cond))			/* left of MPP */
                    {
                        v->VmppOut=v->Vpv+v->VStepsize;			/* change Vref */
                    }
                    else								/* Right of MPP */
                    {
                        v->VmppOut=v->Vpv-v->VStepsize;			/* change Vref */
                    }
                }
            }
            if(v->VmppOut < v->MinVolt) v->VmppOut = v->MinVolt;
            if(v->VmppOut > v->MaxVolt) v->VmppOut = v->MaxVolt;
            v->VpvOld = v->Vpv;
            v->IpvOld = v->Ipv;
        }
        MpptControlMode = 1;
    }
}