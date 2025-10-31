/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */


// MPU6050 register addresses
#define MPU6050_ADDR             0x68
#define MPU6050_WHO_AM_I         0x75
#define MPU6050_PWR_MGMT_1       0x6B
#define MPU6050_SMPLRT_DIV       0x19
#define MPU6050_CONFIG           0x1A
#define MPU6050_GYRO_CONFIG      0x1B
#define MPU6050_ACCEL_CONFIG     0x1C
#define MPU6050_ACCEL_XOUT_H     0x3B
#define MPU6050_GYRO_XOUT_H      0x43
#define MPU6050_TEMP_OUT_H       0x41
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DISPLAY_UPDATE_INTERVAL 200
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

/* USER CODE BEGIN PV */
uint32_t last_display_time = 0;
char display_buffer[64];
uint8_t mpu6050_found_address = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
void LED_Blink(uint16_t delay_ms);
uint8_t MPU6050_Init(uint8_t address);
uint8_t MPU6050_Read_Register(uint8_t reg);
void MPU6050_Write_Register(uint8_t reg, uint8_t value);
void MPU6050_Read_Accel(SensorData* accel);
void MPU6050_Read_Gyro(SensorData* gyro);
float MPU6050_Read_Temperature(void);
void update_display(SensorData accel, SensorData gyro, float temp);
uint8_t I2C_Scan_For_MPU6050(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();

  /* USER CODE BEGIN 2 */
  // Initialize LED
  __HAL_RCC_GPIOC_CLK_ENABLE();
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  // Quick blink to confirm program start
  for(int i = 0; i < 3; i++) {
      LED_Blink(200);
  }

  // Initialize OLED display
  ssd1306_Init();
  ssd1306_Fill(Black);
  ssd1306_SetCursor(0, 0);
  ssd1306_WriteString("Starting...", Font_7x10, White);
  ssd1306_UpdateScreen();
  HAL_Delay(1000);

  // Scan for MPU6050
  ssd1306_Fill(Black);
  ssd1306_SetCursor(0, 0);
  ssd1306_WriteString("Scanning for", Font_7x10, White);
  ssd1306_SetCursor(0, 15);
  ssd1306_WriteString("MPU6050...", Font_7x10, White);
  ssd1306_UpdateScreen();

  uint8_t mpu_address = I2C_Scan_For_MPU6050();

  if (mpu_address == 0) {
      // MPU6050 not found
      ssd1306_Fill(Black);
      ssd1306_SetCursor(0, 0);
      ssd1306_WriteString("MPU6050 Not Found!", Font_7x10, White);
      ssd1306_SetCursor(0, 20);
      ssd1306_WriteString("Check wiring:", Font_6x8, White);
      ssd1306_SetCursor(0, 30);
      ssd1306_WriteString("VCC=3.3V", Font_6x8, White);
      ssd1306_SetCursor(0, 40);
      ssd1306_WriteString("GND connected", Font_6x8, White);
      ssd1306_SetCursor(0, 50);
      ssd1306_WriteString("AD0 to GND/VCC", Font_6x8, White);
      ssd1306_UpdateScreen();

      while(1) {
          LED_Blink(500);
      }
  }

  // Initialize MPU6050
  ssd1306_Fill(Black);
  ssd1306_SetCursor(0, 0);
  ssd1306_WriteString("Initializing", Font_7x10, White);
  ssd1306_SetCursor(0, 15);
  ssd1306_WriteString("MPU6050...", Font_7x10, White);
  ssd1306_UpdateScreen();

  if (!MPU6050_Init(mpu_address)) {
      ssd1306_Fill(Black);
      ssd1306_SetCursor(0, 0);
      ssd1306_WriteString("MPU6050 Init", Font_7x10, White);
      ssd1306_SetCursor(0, 15);
      ssd1306_WriteString("Failed!", Font_7x10, White);
      ssd1306_UpdateScreen();

      while(1) {
          LED_Blink(300);
      }
  }

  // Success
  ssd1306_Fill(Black);
  ssd1306_SetCursor(0, 0);
  ssd1306_WriteString("MPU6050 Ready!", Font_7x10, White);
  ssd1306_SetCursor(0, 20);
  sprintf(display_buffer, "Addr: 0x%02X", mpu_address);
  ssd1306_WriteString(display_buffer, Font_6x8, White);
  ssd1306_UpdateScreen();
  HAL_Delay(2000);

  // Blink LED to show ready
  for(int i = 0; i < 5; i++) {
      LED_Blink(100);
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  SensorData accelerometer, gyroscope;

  while (1)
  {
    // Read sensor data
    MPU6050_Read_Accel(&accelerometer);
    MPU6050_Read_Gyro(&gyroscope);
    float temperature = MPU6050_Read_Temperature();

    // Update display periodically
    if (HAL_GetTick() - last_display_time > DISPLAY_UPDATE_INTERVAL) {
        update_display(accelerometer, gyroscope, temperature);
        last_display_time = HAL_GetTick();

        // Toggle LED to show activity
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    }

    HAL_Delay(50);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{
  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 400000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

// Scan for MPU6050 at both possible addresses
uint8_t I2C_Scan_For_MPU6050(void) {
    uint8_t addresses[] = {0x68, 0x69}; // AD0 low, AD0 high
    uint8_t found_addr = 0;

    for (int i = 0; i < 2; i++) {
        if (HAL_I2C_IsDeviceReady(&hi2c1, addresses[i] << 1, 3, 100) == HAL_OK) {
            // Additional check: read WHO_AM_I register
        	uint8_t whoami = 0;
        	HAL_I2C_Mem_Read(&hi2c1, addresses[i] << 1, MPU6050_WHO_AM_I, I2C_MEMADD_SIZE_8BIT, &whoami, 1, 100);

            if (whoami == 0x68 || whoami == 0x71) { // 0x71 for some MPU6050 clones
                found_addr = addresses[i];
                mpu6050_found_address = found_addr;

                break;
            }
        }
    }

    return found_addr;
}

// Read a single register from MPU6050
uint8_t MPU6050_Read_Register(uint8_t reg) {
    uint8_t data = 0;
    HAL_I2C_Mem_Read(&hi2c1, mpu6050_found_address << 1, reg, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    return data;
}

// Write to a MPU6050 register
void MPU6050_Write_Register(uint8_t reg, uint8_t value) {
    HAL_I2C_Mem_Write(&hi2c1, mpu6050_found_address << 1, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, 100);
}

// MPU6050 Initialization
uint8_t MPU6050_Init(uint8_t address) {
    mpu6050_found_address = address;

    // Wake up the device (clear sleep mode bit)
    MPU6050_Write_Register(MPU6050_PWR_MGMT_1, 0x00);
    HAL_Delay(100);

    // Set sample rate to 1kHz
    MPU6050_Write_Register(MPU6050_SMPLRT_DIV, 0x07);

    // Set accelerometer range to ±2g
    MPU6050_Write_Register(MPU6050_ACCEL_CONFIG, 0x00);

    // Set gyroscope range to ±250°/s
    MPU6050_Write_Register(MPU6050_GYRO_CONFIG, 0x00);

    // Configure digital low pass filter
    MPU6050_Write_Register(MPU6050_CONFIG, 0x06);

    HAL_Delay(100);

    // Verify by reading WHO_AM_I
    uint8_t whoami = MPU6050_Read_Register(MPU6050_WHO_AM_I);
    return (whoami == 0x68 || whoami == 0x71); // Return 1 if successful
}

// Read accelerometer data
void MPU6050_Read_Accel(SensorData* accel) {
    uint8_t data[6];
    HAL_I2C_Mem_Read(&hi2c1, mpu6050_found_address << 1, MPU6050_ACCEL_XOUT_H, I2C_MEMADD_SIZE_8BIT, data, 6, 100);

    accel->x = (int16_t)((data[0] << 8) | data[1]);
    accel->y = (int16_t)((data[2] << 8) | data[3]);
    accel->z = (int16_t)((data[4] << 8) | data[5]);
}

// Read gyroscope data
void MPU6050_Read_Gyro(SensorData* gyro) {
    uint8_t data[6];
    HAL_I2C_Mem_Read(&hi2c1, mpu6050_found_address << 1, MPU6050_GYRO_XOUT_H, I2C_MEMADD_SIZE_8BIT, data, 6, 100);

    gyro->x = (int16_t)((data[0] << 8) | data[1]);
    gyro->y = (int16_t)((data[2] << 8) | data[3]);
    gyro->z = (int16_t)((data[4] << 8) | data[5]);
}

// Read temperature
float MPU6050_Read_Temperature(void) {
    uint8_t data[2];
    HAL_I2C_Mem_Read(&hi2c1, mpu6050_found_address << 1, MPU6050_TEMP_OUT_H, I2C_MEMADD_SIZE_8BIT, data, 2, 100);

    int16_t raw_temp = (int16_t)((data[0] << 8) | data[1]);
    return (raw_temp / 340.0) + 36.53; // Convert to Celsius
}

// Convert raw accelerometer data to g
float accel_to_g(int16_t raw) {
    return raw / 16384.0; // For ±2g range
}

// Convert raw gyroscope data to dps
float gyro_to_dps(int16_t raw) {
    return raw / 131.0; // For ±250 dps range
}

// Update OLED display
void update_display(SensorData accel, SensorData gyro, float temp) {
    ssd1306_Fill(Black);

    // Display accelerometer data
    ssd1306_SetCursor(0, 0);
    ssd1306_WriteString("Accel (g):", Font_6x8, White);

    ssd1306_SetCursor(0, 10);
    sprintf(display_buffer, "X:%.2f", accel_to_g(accel.x));
    ssd1306_WriteString(display_buffer, Font_6x8, White);

    ssd1306_SetCursor(0, 20);
    sprintf(display_buffer, "Y:%.2f", accel_to_g(accel.y));
    ssd1306_WriteString(display_buffer, Font_6x8, White);

    ssd1306_SetCursor(0, 30);
    sprintf(display_buffer, "Z:%.2f", accel_to_g(accel.z));
    ssd1306_WriteString(display_buffer, Font_6x8, White);

    // Display gyroscope data
    ssd1306_SetCursor(64, 0);
    ssd1306_WriteString("Gyro (dps):", Font_6x8, White);

    ssd1306_SetCursor(64, 10);
    sprintf(display_buffer, "X:%.1f", gyro_to_dps(gyro.x));
    ssd1306_WriteString(display_buffer, Font_6x8, White);

    ssd1306_SetCursor(64, 20);
    sprintf(display_buffer, "Y:%.1f", gyro_to_dps(gyro.y));
    ssd1306_WriteString(display_buffer, Font_6x8, White);

    ssd1306_SetCursor(64, 30);
    sprintf(display_buffer, "Z:%.1f", gyro_to_dps(gyro.z));
    ssd1306_WriteString(display_buffer, Font_6x8, White);

    // Display temperature
    ssd1306_SetCursor(0, 45);
    sprintf(display_buffer, "Temp: %.1fC", temp);
    ssd1306_WriteString(display_buffer, Font_6x8, White);

    ssd1306_UpdateScreen();
}

void LED_Blink(uint16_t delay_ms) {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
    HAL_Delay(delay_ms);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
    HAL_Delay(delay_ms);
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
