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

void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    // Configure the main internal regulator output voltage
    HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

    // Initialize the High-Speed Internal (HSI) oscillator and the PLL
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    
    // Turn on the PLL and use HSI (16MHz) as the source
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    
    // Math to get 170 MHz: (16MHz / 4) * 85 / 2 = 170 MHz
    RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4; 
    RCC_OscInitStruct.PLL.PLLN = 85;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
    
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        // Error handler (usually an infinite while(1) loop)
    }

    // Initialize the CPU, AHB and APB buses clocks
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    // Flash latency must be increased for higher clock speeds
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK) {
        // Error handler
    }
}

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
    hi2c1.Init.Timing = 0x00303D5B;

    hi2c1.Init.OwnAddress1 = 0; //Only matters if the Nucleo is the slave, if it's the master then set it to 0
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;// Standard 7 bit address
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0; //Same as OwnAddress1
    hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE; //Stretch mode essentially means that the slave can hold down the clock line to slow the slock down. By Not disabling it, we allow the slave to slow down the clock.

    if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
        // Initialization Error
        while(1){} 
    }


}

void Led_init(void);
void Led_init(void) {

    GPIO_InitTypeDef GPIO_LED = {0};
    
    __HAL_RCC_GPIOA_CLK_ENABLE();


    GPIO_LED.Pin = GPIO_PIN_5;
    GPIO_LED.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_LED.Pull = GPIO_NOPULL;
    GPIO_LED.Speed = GPIO_SPEED_FREQ_LOW;  
    HAL_GPIO_Init(GPIOA, &GPIO_LED);
}


//Without this, HAL_Delay() wouldn't increase and immediately jump to a while(1) loop with our current LED configuration
void SysTick_Handler(void) {
    HAL_IncTick(); // Tells the HAL that 1 millisecond has passed
}

int main(void) {
    HAL_Init();
    //SystemClock_Config();

    I2C1_Init();

    Led_init();

    uint8_t who_am_i_reg_val;

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
    HAL_Delay(2000);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);


    while(1) {
        uint8_t device_found = 0;

        // Loop through all possible 7-bit I2C addresses
        for(uint8_t i = 1; i < 128; i++) {
            
            // HAL_I2C_IsDeviceReady simply sends an address and waits for an ACK ping
            HAL_StatusTypeDef result = HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(i << 1), 2, 20);
            
            if(result == HAL_OK) {
                device_found = 1;
                break; // Stop looking, we found something!
            }
        }

        if (device_found) {
            // SUCCESS! A device responded.
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET); // Turn LED ON solid
            while(1){} // Freeze here permanently so we can see the LED
        } else {
            // FAILURE: No devices responded.
            HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5); // Blink the LED
            HAL_Delay(500); 
        }
    }
}