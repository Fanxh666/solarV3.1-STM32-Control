#ifndef GLOBAL_DATA_H
#define GLOBAL_DATA_H

#include "stm32f1xx_hal.h"




// working statistics. also the dataframe.
typedef struct {
    short id;
    float U1;
    float I1;
    float U2;
    float I2;
} Global_Data_Tmp_electric_device_data_t;


typedef struct {
    char timestamp[18];

    struct {
        char IMSI[16];
        char ICCID[21];
        char MSISDN[20];
    }sim_card;

} Global_data_t;


#endif //GLOBAL_DATA_H
