#include <stdint.h>
#include <stdio.h>
#include <stm32g474xx.h>
#include <stm32g4xx_hal.h>
#include <stm32g4xx_hal_conf.h>
#include "../lib/mpu6050.h"

//First initialize the hi2c1 peripheral
I2C_HandleTypeDef hi2c1;

void SystemClock_Config(void);
void I2C1_Init(void);

void I2C1_Init(void){
    //Need to create a GPIO struct so that we can modify the registers to get the desired output.
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    //Enabling the clock for both I2C1 and GPIOB
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();

    //GPIO configuration
    GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    //Configure the hi2c1 peripheral
    hi2c1.Instance = I2C1;

    //Normally calculated by CubeMX
    hi2c1.Init.Timing = 0x30A0A7FB;

    


}



int main(void) {
    HAL_Init();
    SystemClock_Config();

    I2C1_Init();

    uint8_t who_am_i_reg_val;

    while(1){
        HAL_I2C_Mem_Read(&hi2c1, MPU_ADDRESS, WHO_AM_I, I2C_MEMADD_SIZE_8BIT, &who_am_i_reg_val, 1, HAL_MAX_DELAY);

        if (who_am_i_reg_val == 0x68){
            printf("Found a match");
        }
    }
}