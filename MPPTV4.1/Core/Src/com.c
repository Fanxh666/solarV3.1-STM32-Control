    #include "com.h"
    #include "mppt.h"      // 包含Vin_ref, I_ref等变量声明
    #include "MPPT_FNC.h"  // 包含MPPT_SwitchAlgorithm声明
    #include "ctype.h"     // 包含toupper函数
    #include "string.h"    // 包含字符串处理函数
    #include "stdio.h"     // 包含sscanf函数
    #include "ssa.h"
    #include "PID.h"
    extern PID VINPI;

    extern PowerData powerData;
    extern float nowdutyA;
    extern float Vin_ref;
    extern float I_ref;
    static DebugLog_t debugLog = {0};
    uint8_t g_enable_data_stream=0;

    //extern enum PV_STATE pv_state;
    //extern ControlSetting ctrlSetting;

    /*======module: Command UART======*/

    extern UART_HandleTypeDef huart1;

    static volatile bool com_lock = false;
    static uint8_t com_rxBuffer[COM_RX_BUFFER_SIZE];
    static uint8_t com_aRxBuffer;
    static uint16_t com_rxCnt = 0;

    // RS485方向控制函数
    void COM_SetReceiveMode(void) {
        HAL_GPIO_WritePin(RW1_GPIO_Port, RW1_Pin, GPIO_PIN_RESET);  // 接收模式
        // 添加延时确保方向切换稳定（如果需要）
         for(volatile int i=0; i<10; i++);
    }

    void COM_SetTransmitMode(void) {
        HAL_GPIO_WritePin(RW1_GPIO_Port, RW1_Pin, GPIO_PIN_SET);    // 发送模式
        // 添加延时确保方向切换稳定（如果需要）
        for(volatile int i=0; i<10; i++);
    }


    void COM_clean(){
      memset(com_rxBuffer, 0x00, sizeof(com_rxBuffer));
      com_rxCnt = 0;
    }

    void COM_setup(){
        COM_clean();

        // 初始设置为接收模式
        COM_SetReceiveMode();

        // 确保发送完成标志已清除
        __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_TC);

        // 确保没有正在进行的中断
        HAL_UART_AbortReceive(&huart1);

        // 清除所有标志位
        __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_RXNE);
        __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_IDLE);
        __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_ORE);
        __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_FE);
        __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_NE);
        __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_PE);

        // 确保中断使能
        __HAL_UART_ENABLE_IT(&huart1, UART_IT_RXNE);

        // 等待方向稳定
        volatile uint32_t i;
        for(i = 0; i < 1000; i++);

        // 启动接收中断
        HAL_UART_Receive_IT(&huart1, &com_aRxBuffer, 1);

        // 确保现在处于接收模式
        COM_SetReceiveMode();
    }

    HAL_StatusTypeDef COM_printf(const char* format, ...){
        va_list args;
        uint32_t length;
        uint8_t buff[COM_TX_BUFFER_SIZE];
        HAL_StatusTypeDef res;

        va_start(args,format);
        length = vsnprintf((char*)buff, COM_TX_BUFFER_SIZE, (char*)format, args);
        va_end(args);

        if(length == 0) {
            return HAL_ERROR;
        }

        // 停止接收中断，防止发送过程中产生接收中断
        HAL_UART_AbortReceive(&huart1);

        // 切换到发送模式
        COM_SetTransmitMode();

        // 等待总线空闲
        COM_waitBusy();

        // 发送数据
        res = HAL_UART_Transmit(&huart1, buff, length, 1000);

        // 关键：等待发送完成
        COM_waitBusy();

        // 额外等待：确保最后一个字节完全发送
        // 9600波特率下，1个字节(10位) ≈ 1.04ms
        // 我们等待2ms确保安全
        volatile uint32_t wait_count;
        for(wait_count = 0; wait_count < 7200; wait_count++);  // 约2ms延时

        // 检查TC标志是否置位（发送完成）
        while(!(huart1.Instance->SR & USART_SR_TC));

        // 切换回接收模式
        COM_SetReceiveMode();

        // 清除接收缓冲区中可能残留的数据
        __HAL_UART_CLEAR_FLAG(&huart1, UART_FLAG_RXNE);

        // 重新启动接收中断
        HAL_UART_Receive_IT(&huart1, &com_aRxBuffer, 1);

        return res;
    }


    void COM_waitBusy(){
      while(HAL_UART_GetState(&huart1)==HAL_BUSY);
    }


    void COM_ProcessCommand(char* command) {
        // 命令已经清理过，直接使用
        char cmd_copy[100];
        strncpy(cmd_copy, command, sizeof(cmd_copy)-1);
        cmd_copy[sizeof(cmd_copy)-1] = '\0';

        // 转换为大写以便比较
        for(int i = 0; cmd_copy[i]; i++) {
            cmd_copy[i] = toupper(cmd_copy[i]);
        }

        // 调试输出
        COM_printf("[PROCESS] Command: '%s'\r\n", cmd_copy);

        // 1. HELP命令（最基本的命令）
        if(strcmp(cmd_copy, "HELP") == 0 || strcmp(cmd_copy, "?") == 0) {
            COM_printf("\r\n=== MPPT Controller v4.0 Command List ===\r\n");

            COM_printf("\n[Basic Controls]\r\n");
            COM_printf("  HELP / ?          Show this list\r\n");
            COM_printf("  STATUS            Show detailed system status\r\n");
            COM_printf("  LOG [ON|OFF]      Start/Stop high-speed data stream (for VOFA+)\r\n");
            COM_printf("  SCAN / RESET      Force restart SSA global scan\r\n");

            COM_printf("\n[Mode Selection]\r\n");
            COM_printf("  MODE AUTO         Auto logic (MPPT/CV/Standby)\r\n");
            COM_printf("  MODE MPPT         Force MPPT tracking mode\r\n");
            COM_printf("  MODE VINPI        Debug: Only Vin PI loop (No MPPT)\r\n");
            COM_printf("  MODE CV           Force CV mode (Output Voltage)\r\n");
            COM_printf("  MODE STANDBY      Stop switching\r\n");

            COM_printf("\n[Algorithm Setup]\r\n");
            COM_printf("  ALGO SSA_VIN      SSA (Vin search) *Recommended*\r\n");
            COM_printf("  ALGO SSA_CURRENT  SSA (Current search)\r\n");
            COM_printf("  ALGO PNO          Perturb & Observe (P&O)\r\n");

            COM_printf("\n[Parameter Tuning]\r\n");
            COM_printf("  SET VOLT [val]    Set Target Output Voltage (V)\r\n");
            COM_printf("  SET VIN  [val]    Set Input Voltage Ref (V) for Test\r\n");
            COM_printf("  SET DUTY [val]    Set Fixed Duty Cycle (0.50-0.95)\r\n");
            COM_printf("  SET KP   [val]    Set Vin PI Kp\r\n");
            COM_printf("  SET KI   [val]    Set Vin PI Ki\r\n");

            COM_printf("\n=========================================\r\n");
            return;
        }

            // 2. 其他简单命令
        else if(strcmp(cmd_copy, "STATUS") == 0) {
            CTRL_PrintStatus();
            return;
        }

        else if(strcmp(cmd_copy, "ADC") == 0 || strcmp(cmd_copy, "READ") == 0) {
            //showadcvalue();
            return;
        }

            // [新增] LOG 数据流控制
        else if(strncmp(cmd_copy, "LOG", 3) == 0) {
            // 如果命令只是 "LOG"，默认只打印一次（兼容旧习惯）
            if(strlen(cmd_copy) <= 4) {
                COM_printf("%.3f,%.2f,%.2f,%.3f,%.2f,%.2f\r\n",
                           (float)HAL_GetTick()/1000.0f, // Time (s)
                           Vin_ref,                      // Ref
                           powerData.inputVoltage,       // Vin
                           nowdutyA,                     // Duty
                           powerData.inputCurrent,       // Iin
                           powerData.inputPower          // Power
                );
                return;
            }
            // 处理 LOG ON / LOG OFF
            if(strstr(cmd_copy, "ON")) {
                g_enable_data_stream = 1;
                COM_printf("Data Stream: ENABLED (20ms interval)\r\n");
            }
            else if(strstr(cmd_copy, "OFF")) {
                g_enable_data_stream = 0;
                COM_printf("Data Stream: DISABLED\r\n");
            }
            return;
        }


        else if(strcmp(cmd_copy, "SCAN") == 0 || strcmp(cmd_copy, "RESET") == 0) {
            if(MpptSSAEnable) {
                COM_printf("Manual Scan Triggered! (Reseting SSA...)\r\n");
                SSA_Reset(&ssaAlgo); // 复位算法，状态变为 SSA_IDLE -> SSA_SET_POINT

                // 【可选】如果是占空比模式，可以提示范围
                if(ssaAlgo.current_mode == 0) {
                    COM_printf("Range: %.2f - %.2f\r\n", SSA_XMIN, SSA_XMAX);
                }
            } else {
                COM_printf("Error: SSA is not enabled. Use 'ALGO SSA_DUTY' first.\r\n");
            }
            return;
        }
        else if(strcmp(cmd_copy, "TEST") == 0) {
            COM_printf("Test OK! Communication is working.\r\n");
            return;
        }

            // 3. 带参数的命令
            // MODE命令
        else if(strncmp(cmd_copy, "MODE ", 5) == 0) {
            // 提取模式参数
            char* mode = cmd_copy + 5;

            if(strstr(mode, "AUTO")) {
                CTRL_SetMode(0);
            }
            else if(strstr(mode, "MPPT")) {
                // 进入MPPT追踪模式，使用当前选择的算法
                ctrlSetting.manualModeEnable = 1;
                ctrlSetting.mpptModeEnable = 1;
                pv_state = PV_MPPT_TRACK;
                COM_printf("Mode: MPPT TRACKING\r\n");

                // 显示当前使用的算法
                if (MpptSSAEnable) {
                    if (ssaAlgo.current_mode == 1) {
                        COM_printf("Using: SSA Current Mode\r\n");
                    } else if (ssaAlgo.current_mode == 2) {
                        COM_printf("Using: SSA Vin Mode\r\n");
                    } else {
                        // current_mode == 0
                        COM_printf("Using: SSA Duty Mode (Direct PWM)\r\n");
                    }
                } else {
                    COM_printf("Using: P&O Algorithm\r\n");
                }
            }
            else if(strstr(mode, "CV")) {
                CTRL_SetMode(2);
            }
            else if(strstr(mode, "CC") || strstr(mode, "CURRENT")) {
                CTRL_SetMode(3);
            }
            else if(strstr(mode, "STANDBY") || strstr(mode, "OFF")) {
                ctrlSetting.manualModeEnable = 1;
                pv_state = PV_STANDBY;
                COM_printf("Mode: FORCED STANDBY\r\n");
            }else if(strstr(mode, "VINPI")) {

                ctrlDebugMode = CTRL_VIN_PI_TEST;

                pv_state = PV_STANDBY;          // 停掉状态机
                MpptSSAEnable = 0;              // 保险起见
                MpptControlMode = 1;            // VIN PI

                COM_printf("=== VIN PI TEST MODE ===\r\n");
                COM_printf("Only Vin PI loop enabled\r\n");
                COM_printf("Vin_ref = %.2f V\r\n", Vin_ref);
            }
            else if(strstr(mode, "NORMAL")) {

                ctrlDebugMode = CTRL_NORMAL;
                control_init();   // 直接复位一切
                COM_printf("Return to NORMAL control mode\r\n");
            }
            else {
                COM_printf("Usage: MODE [AUTO|MPPT|CV|CC|STANDBY]\r\n");
            }
            return;
        }

            // SET命令
        else if(strncmp(cmd_copy, "SET ", 4) == 0) {
            char* param = cmd_copy + 4;

            if(strncmp(param, "VOLT ", 5) == 0) {
                float voltage;
                if(sscanf(param + 5, "%f", &voltage) == 1) {
                    CTRL_SetVoltage(voltage);
                } else {
                    COM_printf("Usage: SET VOLT <voltage>\r\n");
                }
            }
            else if(strncmp(param, "DUTY ", 5) == 0) {
                float duty;
                if(sscanf(param + 5, "%f", &duty) == 1) {
                    if(duty >= 0.3f && duty <= 0.95f) {
                        setboostduty(duty);
                        //Smooth_Transition_To_Duty(duty);
                        COM_printf("Duty set to: %.3f\r\n", duty);
                    } else {
                        COM_printf("Error: Duty must be 0.3~0.95\r\n");
                    }
                }
            }else if(strncmp(param, "VIN ", 4) == 0) {
                float vin;
                if(sscanf(param + 4, "%f", &vin) == 1) {
                    if(vin >= 15.0f && vin <= 60.0f) {
                        Vin_ref = vin;
                        COM_printf("Input voltage reference set to: %.2f V\r\n", Vin_ref);
                    } else {
                        COM_printf("Error: VIN out of range (15V ~ 60V)\r\n");
                    }
                } else {
                    COM_printf("Usage: SET VIN <voltage>\r\n");
                }
            }// [新增] SET KP 命令
            else if(strncmp(param, "KP ", 3) == 0) {
                float val;
                if(sscanf(param + 3, "%f", &val) == 1) {
                    VINPI.Kp = val;
                    COM_printf("VIN PI Kp set to: %.5f\r\n", VINPI.Kp);
                }
            }

                // [新增] SET KI 命令
            else if(strncmp(param, "KI ", 3) == 0) {
                float val;
                if(sscanf(param + 3, "%f", &val) == 1) {
                    VINPI.Ki = val;
                    COM_printf("VIN PI Ki set to: %.5f\r\n", VINPI.Ki);
                }
            }
            else {
                COM_printf("Usage: SET [VOLT|DUTY] <value>\r\n");
            }
            return;
        }

            // 算法命令
    //    else if(strstr(cmd_copy, "SSA ON")) {
    //        MpptSSAEnable = 1;
    //        COM_printf("SSA Algorithm Enabled\r\n");
    //        SSA_Reset(&ssaAlgo);
    //        return;
    //    }
    //    else if(strstr(cmd_copy, "SSA OFF")) {
    //        MpptSSAEnable = 0;
    //        COM_printf("SSA Algorithm Disabled\r\n");
    //        return;
    //    }

        else if(strstr(cmd_copy, "ALGO PNO")) {
            MPPT_SwitchAlgorithm(1);
            COM_printf("Algorithm: P&O (current mode)\r\n");
            COM_printf("Note: Use 'MODE MPPT' to start tracking\r\n");
            return;
        }
        else if(strstr(cmd_copy, "ALGO BASIC")) {
            MPPT_SwitchAlgorithm(2);
            COM_printf("Algorithm: SSA (duty mode)\r\n");
            COM_printf("Note: Use 'MODE MPPT' to start tracking\r\n");
            return;
        }else if(strstr(cmd_copy, "ALGO IMP")) {
            MPPT_SwitchAlgorithm(3);
            //SSA_Reset(&ssaAlgo);
            COM_printf("Algorithm: ISSA\r\n");
            COM_printf("Note: Use 'MODE MPPT' to start tracking\r\n");
            return;
        }
            // 4. 未知命令
        else {
            COM_printf("Unknown command: '%s'\r\n", command);
            COM_printf("Type 'HELP' for available commands\r\n");
            return;
        }
    }

    void COM_receive(){
        if(com_lock) return;

        if(com_rxCnt >= COM_RX_BUFFER_SIZE){
            COM_clean();
            HAL_UART_Receive_IT(&huart1, &com_aRxBuffer, 1);
            return;
        }

        // 存储接收到的字符
        com_rxBuffer[com_rxCnt++] = com_aRxBuffer;

        // 检查是否收到完整命令
        // 支持 \r, \n, \r\n 作为行结束符
        if(com_aRxBuffer == '\n' || com_aRxBuffer == '\r') {
            // 确保字符串以null结尾
            if (com_rxCnt < COM_RX_BUFFER_SIZE) {
                com_rxBuffer[com_rxCnt] = '\0';
            } else {
                com_rxBuffer[COM_RX_BUFFER_SIZE-1] = '\0';
            }

            // 调试信息：显示原始接收数据
            COM_printf("[RAW] Received %d bytes: ", com_rxCnt);
            for(uint16_t i = 0; i < com_rxCnt; i++) {
                if(com_rxBuffer[i] >= 32 && com_rxBuffer[i] <= 126) {
                    COM_printf("'%c'(%02X) ", com_rxBuffer[i], com_rxBuffer[i]);
                } else {
                    COM_printf("[%02X] ", com_rxBuffer[i]);
                }
            }
            COM_printf("\r\n");

            // 清理命令（移除所有控制字符）
            char cleaned_cmd[COM_RX_BUFFER_SIZE];
            int clean_idx = 0;

            for(int i = 0; i < com_rxCnt && clean_idx < COM_RX_BUFFER_SIZE-1; i++) {
                // 保留可打印字符（包括空格）
                if(com_rxBuffer[i] >= 32 && com_rxBuffer[i] <= 126) {
                    cleaned_cmd[clean_idx++] = com_rxBuffer[i];
                }
            }
            cleaned_cmd[clean_idx] = '\0';

            COM_printf("[CLEAN] Command: '%s'\r\n", cleaned_cmd);

            // 如果清理后的命令不为空，则处理它
            if(clean_idx > 0) {
                COM_ProcessCommand(cleaned_cmd);
            }

            // 清除接收缓冲区
            COM_clean();
        }

        // 重新启动接收中断
        HAL_UART_Receive_IT(&huart1, &com_aRxBuffer, 1);
    }



    // 添加函数显示接收到的数据
    void COM_ShowReceivedData(void) {
        if(com_rxCnt > 0) {
            COM_printf("Received %d bytes: ", com_rxCnt);
            for(uint16_t i = 0; i < com_rxCnt; i++) {
                COM_printf("%02X ", com_rxBuffer[i]);
            }
            COM_printf("\r\n");
        }
    }
    void COM_Check485Status(void) {
        GPIO_PinState dir_pin = HAL_GPIO_ReadPin(RW1_GPIO_Port, RW1_Pin);
        GPIO_PinState rx_pin = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10);  // USART1 RX pin
        GPIO_PinState tx_pin = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_9);   // USART1 TX pin

        COM_printf("485 Status:\r\n");
        COM_printf("  DIR Pin (RW1): %s\r\n", dir_pin == GPIO_PIN_SET ? "HIGH(TX)" : "LOW(RX)");
        COM_printf("  RX Pin (PA10): %s\r\n", rx_pin == GPIO_PIN_SET ? "HIGH" : "LOW");
        COM_printf("  TX Pin (PA9): %s\r\n", tx_pin == GPIO_PIN_SET ? "HIGH" : "LOW");

        // 检查USART1状态寄存器
        COM_printf("  USART1 SR: 0x%04X\r\n", huart1.Instance->SR);
        COM_printf("  USART1 DR: 0x%02X\r\n", huart1.Instance->DR & 0xFF);
    }

    void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
    {
        if (huart->Instance == USART1) {
            // 确保在接收模式下处理数据
            COM_receive();
        }
    }

//    void Debug_Log_FromISR(const char *fmt, ...)
//    {
//        if (debugLog.flag) return;  // 上一条还没处理完
//
//        va_list args;
//        va_start(args, fmt);
//        vsnprintf(debugLog.buf, DEBUG_LOG_SIZE, fmt, args);
//        va_end(args);
//
//        debugLog.flag = 1;
//    }
//
//    void Debug_Process(void)
//    {
//        if (debugLog.flag)
//        {
//            COM_printf("%s\r\n", debugLog.buf);
//            debugLog.flag = 0;
//        }
//    }
