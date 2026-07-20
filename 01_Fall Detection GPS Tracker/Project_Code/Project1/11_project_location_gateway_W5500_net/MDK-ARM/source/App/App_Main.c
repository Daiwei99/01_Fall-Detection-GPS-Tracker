#include "App_Main.h"



void App_Main(void){


    Int_LoRa_LLCC68_Init();
    Int_W5500_Init();


    while (1)
    {
        printf("GeteWay App Main...\n");
        uint8_t buffer[256] = {0};
        uint16_t buffer_len = 0;
        Int_LoRa_LLCC68_ReceiveData(buffer, &buffer_len);

        if (buffer_len > 0)
        {
            // printf("Received Data: %s\n", buffer);
            Int_W5500_SendData(buffer,buffer_len);
            /* code */
        }
        HAL_Delay(3000);

        /* code */
    }

   

    // while (1)
    // {
    //     Int_W5500_SendData("drx11", 5);
    //     /* code */
    //     HAL_Delay(3000);
    // }
    
}
