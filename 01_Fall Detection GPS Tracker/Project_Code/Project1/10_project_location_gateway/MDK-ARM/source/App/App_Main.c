#include "App_Main.h"



void App_Main(void){

    Int_LoRa_LLCC68_Init();

    while (1)
    {
        printf("GeteWay App Main...\n");
        uint8_t buffer[256] = {0};
        uint16_t buffer_len = 0;
        Int_LoRa_LLCC68_ReceiveData(buffer, &buffer_len);

        if (buffer_len > 0)
        {
            printf("Received Data: %s\n", buffer);
            /* code */
        }
        HAL_Delay(3000);

        /* code */
    }
    
}
