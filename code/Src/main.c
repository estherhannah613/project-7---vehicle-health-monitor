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
#include "can.h"
#include "spi.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FreeRTOS.h"
#include "Task.h"
#include "lcd.h" // Your LCD library header
#include "stdbool.h"
#include "stdio.h"
#include <stdio.h>
#include "string.h"

#include "rc522.h"
#include "tm1637.h"
#include "eeprom.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TEMP_THRESHOLD    30  // °C
#define DIO_PIN           GPIO_PIN_8
#define CLK_PIN           GPIO_PIN_9
#define TM1637_GPIO_PORT  GPIOA
#define LED_RED_PORT      GPIOC
#define LED_RED_PIN       GPIO_PIN_7
#define LED_GREEN_PORT    GPIOC
#define LED_GREEN_PIN     GPIO_PIN_6

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
extern CAN_HandleTypeDef hcan1;
extern SPI_HandleTypeDef hspi1;
static volatile uint8_t received_temp = 0;
static volatile uint8_t received_humidity = 0;
static volatile uint8_t received_vib_status = 0;
static volatile bool new_data_flag = false;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void vRFIDtask(void *pvParameters);
void vEnvMonitorTask(void *pvParameters);

void starting_show1(void);
void init_uids(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// --- CAN RX Callback ---
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    CAN_RxHeaderTypeDef RxHeader;
    uint8_t RxData[8];

    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &RxHeader, RxData) == HAL_OK)
    {
        if (RxHeader.IDE == CAN_ID_STD)
        {
            if (RxHeader.StdId == 0x101 && RxHeader.DLC == 2)
            {
                received_temp = RxData[0];
                received_humidity = RxData[1];
                new_data_flag = true;
            }
            else if (RxHeader.StdId == 0x102 && RxHeader.DLC == 1)
            {
                received_vib_status = RxData[0];
                new_data_flag = true;
            }
        }
    }
}

// --- Helper: display temperature on TM1637 ---
static void DisplayTemperature(uint8_t temp)
{
    int tens = temp / 10;
    int ones = temp % 10;

    TM1637_display_digit(DIO_PIN, CLK_PIN, 0, tens);
    TM1637_display_digit(DIO_PIN, CLK_PIN, 1, ones);
}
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
  MX_CAN1_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */

  LcdInit();
  	starting_show1();
  	HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);  // CS High (inactive)
  	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);  // RST High (not reset)

  	RC522_Init();
  	LcdFxn(0, 0x01);
  	lprint(0x80,"Welcome");
  	HAL_Delay(1500);
  	LcdFxn(0, 0x01);

  	xTaskCreate(vRFIDtask, "rfid", 256, NULL, 1, NULL);
  	vTaskStartScheduler();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void vEnvMonitorTask(void *pvParameters)
{
    // --- Configure CAN Filter ---
    CAN_FilterTypeDef sFilterConfig;
    sFilterConfig.FilterBank = 0;
    sFilterConfig.FilterMode = CAN_FILTERMODE_IDLIST;
    sFilterConfig.FilterScale = CAN_FILTERSCALE_16BIT;
    sFilterConfig.FilterIdHigh = (0x101 << 5);
    sFilterConfig.FilterIdLow  = (0x102 << 5);
    sFilterConfig.FilterMaskIdHigh = 0;
    sFilterConfig.FilterMaskIdLow  = 0;
    sFilterConfig.FilterFIFOAssignment = CAN_RX_FIFO0;
    sFilterConfig.FilterActivation = ENABLE;
    sFilterConfig.SlaveStartFilterBank = 14;

    if (HAL_CAN_ConfigFilter(&hcan1, &sFilterConfig) != HAL_OK)
        Error_Handler();

    if (HAL_CAN_Start(&hcan1) != HAL_OK)
        Error_Handler();

    if (HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
        Error_Handler();

    // --- Initial Display ---
    LcdInit();
    lprint(0x80, "Waiting for data");

    HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, GPIO_PIN_RESET);

    for (;;)
    {
        if (new_data_flag)
        {
            new_data_flag = false;

            // --- LCD Display ---
            char line1[17];
            char line2[17];
            sprintf(line1, "Temp:%02dC H:%02d", received_temp, received_humidity);
            sprintf(line2, "Vibration:%s", received_vib_status ? "YES " : "NO  ");
            lprint(0x80, line1);
            lprint(0xC0, line2);

            // --- 7-Segment Display ---
            DisplayTemperature(received_temp);

            // --- LED Status ---
            if (received_vib_status)
            {
                HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, GPIO_PIN_SET);
                HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, GPIO_PIN_RESET);
            }
            else
            {
                HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, GPIO_PIN_RESET);
                HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, GPIO_PIN_SET);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

void vRFIDtask(void *pvParameters)
{
    uint8_t uid[5];

    for (;;)
    {
        if (RC522_Check(uid) == MI_OK)
        {
            char buffer[32];
            sprintf(buffer, "%02X%02X%02X%02X", uid[0], uid[1], uid[2], uid[3]);
            printf("UID: %s\r\n", buffer);

            if (strcmp(buffer, "830C381C") == 0 ||
                strcmp(buffer, "B3F2421C") == 0 ||
                strcmp(buffer, "C3C3B1FA") == 0)
            {
                LcdFxn(0, 0x01);
                lprint(0x80, "Access Granted!");
                lprint(0xC0, buffer);
                HAL_Delay(1500);

                LcdFxn(0, 0x01);
                lprint(0x80, "A) Entry");
                lprint(0xC0, "B) Logout");
                while (1)
                {
                    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_7) == GPIO_PIN_RESET) // A) Entry
                    {
                        LcdFxn(0, 0x01);
                        lprint(0x80, "Entry Mode");
                        //form task
                        xTaskCreate(vEnvMonitorTask, "env", 256, NULL, 1, NULL);
                        HAL_Delay(1000);
                        return;
                    }
                    else if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_3) == GPIO_PIN_RESET) // B) Logout
                    {
                        LcdFxn(0, 0x01);
                        lprint(0x80, "Logging out...");
                        HAL_Delay(1500);
                        LcdFxn(0, 0x01);
                        break;
                    }
                    vTaskDelay(pdMS_TO_TICKS(100));
                }
            }
            else
            {
                LcdFxn(0, 0x01);
                lprint(0x80, "Access Denied!");
                lprint(0xC0, buffer);
                HAL_Delay(1500);
                LcdFxn(0, 0x01);
            }
        }
        else
        {
            lprint(0x80, "Scan your card...");
        }

        vTaskDelay(pdMS_TO_TICKS(300));
    }
}



void vTempTask(void *pvParameters){
	TM1637_display_digit(8,9,0,2);
	TM1637_display_digit(8,9,1,4);
}
/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM2 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM2) {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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

#ifdef  USE_FULL_ASSERT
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
