# Serial to 4G MQTT Reporter. Embedded Firmware

## Hardware Configuration
- **Chip**: STM32F103RETx
- **Package**: LQFP64
- **Link script**: STM32F103RETx_FLASH.ld
    - Firmware 0~45.320KB
- **Connectivity**

    | Ports              | Usage           | Pins                | Baud Rate  | Setting          |
    |--------------------|-----------------|---------------------|------------|------------------|
    | uart3<br/>(type-c) | Debug           | PB10(T)<br/>PB11(R) | 115200 bps | Write, DMA       |
    | uart2              | Telecom         | PA02(T)<br/>PA03(R) | 115200 bps | Read, Write, DMA |
    | uart1              | Data Collection | PA09(T)<br/>PA10(R) | 115200 bps | Read, DMA        |

- **Timers**
    - TIM 2: 
      - NVIC,
      - Freq: 1000Hz,
      - Started during Advanced Reception,
      - Stop when Reception is terminated

## Software Configuration
- **OverViews**

    - ``` TMO.h```, ``` TMO.c```:
    Advanced Transmission & Reception with Timed-Out and Data-Resolving. 

    - ```MQTT.h```, ```MQTT_Marcos.h```, ```MQTT_TMO_Resov_methods.h```: 
    Config 4G module, and MQTT related utilities. 

    - ```localcom_485.h```, ```localcom_485.c```:
    Communicate with Electric Current Manifold, read Events and Data
    Transmited by ECM.
        
      
