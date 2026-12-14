/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "pcf8591.h"
#include "l3g4200d.h"
#include "ssd1315.h"
#include "gps_nmea.h"
#include "smartdrive_fsm.h"
#include "max7219.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/

/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void I2C_Scanner(void)
{
    char msg[64];
    uint8_t found = 0;

    snprintf(msg, sizeof(msg), "\r\n--- Iniciando Varredura I2C1 ---\r\n");
    HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);

    for (uint8_t addr = 1; addr < 128; addr++)
    {
        // A HAL exige o endereco de 7 bits deslocado 1 bit para a esquerda
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr << 1), 2, 10) == HAL_OK)
        {
            snprintf(msg, sizeof(msg), "Dispositivo encontrado: 0x%02X (8-bit: 0x%02X)\r\n", addr, (addr << 1));
            HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);
            found++;
        }
    }

    if (found == 0)
    {
        snprintf(msg, sizeof(msg), "Nenhum dispositivo I2C encontrado!\r\n");
        HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);
    }
    else
    {
        snprintf(msg, sizeof(msg), "Total encontrado: %d dispositivo(s).\r\n", found);
        HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 100);
    }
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
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();

  /* USER CODE BEGIN 2 */
  MAX7219_Init();
  const char *csv_header = "time_ms,state,alerts,accel_pct,mv_ch3,gx_dps,gy_dps,gz_dps,gps_fix,gps_rx\r\n";
  HAL_UART_Transmit(&huart2, (uint8_t *)csv_header, strlen(csv_header), 100);
  SD_Context_t sd_ctx;
  SD_FSM_Init(&sd_ctx);
  GPS_Init(&huart1);
  if (SSD1315_Init(&hi2c1) == HAL_OK) {
      SSD1315_Clear();
      SSD1315_DrawString(0, 0, "SMARTDRIVE");
      SSD1315_DrawString(0, 2, "OLED OK");
      SSD1315_Update(&hi2c1);
      HAL_Delay(500);
  }
  I2C_Scanner();
  char msg[160];
  if (L3G4200D_Init(&hi2c1) == HAL_OK) {
      const char *ok = "L3G4200D inicializado (WHO_AM_I = 0xD3)\r\n";
      HAL_UART_Transmit(&huart2, (uint8_t *)ok, strlen(ok), 100);
  } else {
      const char *err = "Falha ao inicializar L3G4200D!\r\n";
      HAL_UART_Transmit(&huart2, (uint8_t *)err, strlen(err), 100);
  }
  /* USER CODE END 2 */

  /* Initialize leds */
  BSP_LED_Init(LED_GREEN);

  /* Initialize USER push-button, will be used to trigger an interrupt each time it's pressed.*/
  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint8_t adc[4] = {0};
  L3G4200D_RawData_t gyro;
  char line[22];
  GPS_Data_t gps = {0};
  uint32_t last_update = 0;

  uint8_t screen_idx = 0;           // 0: Resumo | 1: Giroscópio | 2: GPS
  uint8_t btn_prev = 1;             // PC13 solto = 1 (pull-up)
  uint32_t last_btn_ms = 0;
  uint8_t force_oled_refresh = 0;

  while (1)
  {
	  // 1. Processa continuamente as linhas NMEA recebidas por interrupção na USART1
	      GPS_Process();

	      // 2. Leitura do botão azul B1 (PC13) com debounce de 200 ms
	      uint32_t now = HAL_GetTick();
	      uint8_t btn_now = (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET) ? 0 : 1;

	      if (btn_prev == 1 && btn_now == 0 && (now - last_btn_ms) >= 200)
	      {
	          last_btn_ms = now;
	          screen_idx = (uint8_t)((screen_idx + 1) % 3);
	          force_oled_refresh = 1;
	      }
	      btn_prev = btn_now;

	      // 3. Executa leitura dos sensores, FSM, telemetria e OLED a cada 250 ms (ou ao trocar de tela)
	      if (force_oled_refresh || (now - last_update) >= 250)
	      {
	          uint8_t is_periodic = ((now - last_update) >= 250) ? 1 : 0;
	          if (is_periodic) {
	              last_update = now;
	          }
	          force_oled_refresh = 0;

	          int len = 0;
	          uint16_t mv_ch3 = 0;
	          int32_t dps_x = 0, dps_y = 0, dps_z = 0;
	          uint8_t adc_ok = 0;
	          uint8_t gyro_ok = 0;

	          // Leitura do PCF8591 (ADC)
	          if (PCF8591_ReadAll(&hi2c1, adc) == HAL_OK)
	          {
	              adc_ok = 1;
	              mv_ch3 = (uint16_t)((adc[3] * 3300UL) / 255UL);
	          }

	          HAL_Delay(5);

	          // Leitura do L3G4200D (Giroscópio)
	          if (L3G4200D_ReadRaw(&hi2c1, &gyro) == HAL_OK)
	          {
	              gyro_ok = 1;
	              dps_x = ((int32_t)gyro.x * 875) / 100000;
	              dps_y = ((int32_t)gyro.y * 875) / 100000;
	              dps_z = ((int32_t)gyro.z * 875) / 100000;
	          }

	          // Atualização da Máquina de Estados (Alertas) e LED LD2 (PA5)
	          SD_State_t st = SD_FSM_Update(&sd_ctx,
	                                        adc_ok ? adc[3] : 0,
	                                        gyro_ok ? dps_x : 0,
	                                        gyro_ok ? dps_y : 0,
	                                        gyro_ok ? dps_z : 0,
	                                        now);

	          // Atualiza a matriz 8x8 com o ícone do estado atual (pisca a cada ~250 ms no CRITICO)
	          uint8_t blink = (uint8_t)((now / 250U) & 0x01U);
	          MAX7219_ShowState(st, blink);
	          if (st == SD_STATE_NORMAL)
	          {
	              HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
	          }
	          else if (st == SD_STATE_CRITICO)
	          {
	              HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
	          }
	          else
	          {
	              HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
	          }

	          GPS_GetData(&gps);

	          // Envia telemetria na USART2 apenas no ciclo periódico de 250 ms
	          if (is_periodic)
	          {
	              len = snprintf(msg, sizeof(msg),
	                             "%lu,%s,%lu,%u,%u,%ld,%ld,%ld,%u,%lu\r\n",
	                             now,
	                             SD_FSM_StateName(st),
	                             sd_ctx.alert_count,
	                             adc_ok ? sd_ctx.accel_pct : 0U,
	                             adc_ok ? mv_ch3 : 0U,
	                             gyro_ok ? dps_x : 0L,
	                             gyro_ok ? dps_y : 0L,
	                             gyro_ok ? dps_z : 0L,
	                             gps.fix_valid,
	                             gps.sentences_rx);

	              HAL_UART_Transmit(&huart2, (uint8_t *)msg, len, 100);
	          }

	          HAL_Delay(5);

	          // 4. Atualização do Display OLED conforme a tela selecionada
	          SSD1315_Clear();

	          if (screen_idx == 0)
	          {
	              // TELA 1/3: RESUMO
	              snprintf(line, sizeof(line), "1/3 ST:%s", SD_FSM_StateName(st));
	              SSD1315_DrawString(0, 0, line);

	              snprintf(line, sizeof(line), "ALERTAS: %lu", sd_ctx.alert_count);
	              SSD1315_DrawString(0, 2, line);

	              if (adc_ok) {
	                  snprintf(line, sizeof(line), "ACEL:%3u %4uMV", sd_ctx.accel_pct, mv_ch3);
	              } else {
	                  snprintf(line, sizeof(line), "ADC: ERRO");
	              }
	              SSD1315_DrawString(0, 4, line);

	              if (gps.fix_valid) {
	                  snprintf(line, sizeof(line), "GPS:FIX %s", gps.speed_knots);
	              } else {
	                  snprintf(line, sizeof(line), "GPS:WAIT %lu", gps.sentences_rx);
	              }
	              SSD1315_DrawString(0, 6, line);
	          }
	          else if (screen_idx == 1)
	          {
	              // TELA 2/3: GIROSCÓPIO
	              SSD1315_DrawString(0, 0, "2/3 GYRO DPS");

	              if (gyro_ok) {
	                  snprintf(line, sizeof(line), "GX: %4ld", dps_x);
	                  SSD1315_DrawString(0, 2, line);

	                  snprintf(line, sizeof(line), "GY: %4ld", dps_y);
	                  SSD1315_DrawString(0, 4, line);

	                  snprintf(line, sizeof(line), "GZ: %4ld", dps_z);
	                  SSD1315_DrawString(0, 6, line);
	              } else {
	                  SSD1315_DrawString(0, 3, "GYRO: ERRO");
	              }
	          }
	          else
	          {
	              // TELA 3/3: GPS
	              SSD1315_DrawString(0, 0, "3/3 GPS NEO-6M");

	              if (gps.fix_valid) {
	                  snprintf(line, sizeof(line), "LA:%s%c", gps.lat, gps.lat_dir);
	                  SSD1315_DrawString(0, 2, line);

	                  snprintf(line, sizeof(line), "LO:%s%c", gps.lon, gps.lon_dir);
	                  SSD1315_DrawString(0, 4, line);

	                  snprintf(line, sizeof(line), "SPD:%s", gps.speed_knots);
	                  SSD1315_DrawString(0, 6, line);
	              } else {
	                  SSD1315_DrawString(0, 2, "STATUS: SEM FIX");

	                  snprintf(line, sizeof(line), "UTC: %s", gps.utc_time[0] ? gps.utc_time : "--");
	                  SSD1315_DrawString(0, 4, line);

	                  snprintf(line, sizeof(line), "RX RMC: %lu", gps.sentences_rx);
	                  SSD1315_DrawString(0, 6, line);
	              }
	          }

	          SSD1315_Update(&hi2c1);
	      }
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
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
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
  hi2c1.Init.Timing = 0x10D19CE4;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  // Estado inicial seguro: CS em HIGH, DIN e CLK em LOW
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_4, GPIO_PIN_SET);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5 | GPIO_PIN_10, GPIO_PIN_RESET);

  // Configura PB4 (CS), PB5 (DIN) e PB10 (CLK) como saída push-pull
  GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    GPS_RxCallback(huart);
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
