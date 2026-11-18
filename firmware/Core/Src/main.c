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
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

LPTIM_HandleTypeDef hlptim1;

SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */

volatile uint8_t btn1_pressed = 0;
volatile uint8_t btn2_pressed = 0;
uint8_t backlight_state = 0; //0 - wyłączone; 1 - włączone

// Bufor ramki: 128 linii po 16 bajtów (128 pikseli)
uint8_t disp_buffer[128][16];

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI1_Init(void);
static void MX_TIM1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_LPTIM1_Init(void);
/* USER CODE BEGIN PFP */

// Funkcja pomocnicza: Odwraca kolejność bitów w bajcie (wymóg adresowania ekranu Sharp)

uint8_t Reverse_Byte(uint8_t b) {
    b = (b & 0xF0) >> 4 | (b & 0x0F) << 4;
    b = (b & 0xCC) >> 2 | (b & 0x33) << 2;
    b = (b & 0xAA) >> 1 | (b & 0x55) << 1;
    return b;
}

// Minimalistyczna czcionka 5x7 (Cyfry 0-9 i dwukropek)
const uint8_t font5x7[11][5] = {
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // 9
    {0x00, 0x36, 0x36, 0x00, 0x00}  // : (indeks 10)
};

// Funkcja rysująca testowy wzór na ekranie (GENEROWANIE W LOCIE)
void Sharp_Draw_Checkerboard(void) {
    uint8_t cmd_update = 0x80; // Flaga M0 = 1 (Update Mode)
    uint8_t dummy = 0x00;
    
    // 1. Podnosimy Chip Select
    HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin, GPIO_PIN_SET);
    
    // 2. Wysyłamy komendę rozpoczęcia zapisu
    HAL_SPI_Transmit(&hspi1, &cmd_update, 1, 100);
    
    // 3. Pętla przesyłająca dane dla każdej z 128 linii
    for (uint8_t line = 1; line <= 128; line++) {
        // Wysłanie odwróconego adresu linii
        uint8_t addr = Reverse_Byte(line);
        HAL_SPI_Transmit(&hspi1, &addr, 1, 100);
        
        // Przygotowanie 16 bajtów danych bezpośrednio przed wysłaniem
        uint8_t line_data[16];
        for (int i = 0; i < 16; i++) {
            if ((line / 16) % 2 == 0) {
                line_data[i] = 0x0F; 
            } else {
                line_data[i] = 0xF0; 
            }
        }
        
        // Wysłanie 16 bajtów na ekran
        HAL_SPI_Transmit(&hspi1, line_data, 16, 100);
        
        // Wysłanie 1 bajtu "dummy" na koniec każdej linii
        HAL_SPI_Transmit(&hspi1, &dummy, 1, 100);
    }
    
    // 4. Wysłanie finałowego bajtu "dummy" zamykającego cały transfer
    HAL_SPI_Transmit(&hspi1, &dummy, 1, 100);
    
    // 5. Opuszczenie Chip Select
    HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin, GPIO_PIN_RESET);
}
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
  MX_SPI1_Init();
  MX_TIM1_Init();
  MX_USART1_UART_Init();
  MX_ADC1_Init();
  MX_LPTIM1_Init();
  /* USER CODE BEGIN 2 */
	HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  __HAL_TIM_MOE_ENABLE(&htim1);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);

	// Adresy I2C przesunięte w lewo dla biblioteki HAL
  const uint16_t LTR303_ADDR = 0x29 << 1;
  const uint16_t RV3028_ADDR = 0x52 << 1;

	printf("\r\n--- Inicjalizacja czujników ---\r\n");
	
	HAL_Delay(105);

	// Wybudzenie czujnika swiatla LTR-303 (Rejestr 0x80, wartosc 0x01 - Active mode)
  uint8_t ltr_active_cmd = 0x01;
  HAL_I2C_Mem_Write(&hi2c1, LTR303_ADDR, 0x80, 1, &ltr_active_cmd, 1, 100);

	// Czekamy minimum 10ms az czujnik sie obudzi do trybu aktywnego
  HAL_Delay(15);

	/*/ --- JEDNORAZOWE PROGRAMOWANIE EEPROM RTC (64 Hz) ---
  printf("Rozpoczynam programowanie EEPROM w RV-3028...\r\n");
  fflush(stdout);

  uint8_t eepw_reg = 0x27;   // Adres rejestru hasła EEPW
  uint8_t eecmd_reg = 0x2B;  // Adres rejestru komend EECMD
  uint8_t clkout_reg = 0x35; // Adres rejestru EEPROM Clkout
  uint8_t val;

  // 1. Wyłączenie ochrony zapisu EEPROM 
  // Zgodnie ze specyfikacją należy wpisać 0x00, a następnie 0x11 do rejestru EEPW
  val = 0x00;
  HAL_I2C_Mem_Write(&hi2c1, RV3028_ADDR, eepw_reg, 1, &val, 1, 100);
  val = 0x11;
  HAL_I2C_Mem_Write(&hi2c1, RV3028_ADDR, eepw_reg, 1, &val, 1, 100);

  // 2. Wpisanie naszej konfiguracji (0x83 = 64 Hz i włączone wyjście) do RAM (EEPROM Clkout)
  val = 0x83;
  HAL_I2C_Mem_Write(&hi2c1, RV3028_ADDR, clkout_reg, 1, &val, 1, 100);

  // 3. Wysłanie komendy "Update EEPROM" (0x11 do rejestru EECMD)
  val = 0x11;
  HAL_I2C_Mem_Write(&hi2c1, RV3028_ADDR, eecmd_reg, 1, &val, 1, 100);

  // 4. Oczekiwanie na zakończenie fizycznego zapisu do pamięci EEPROM
  HAL_Delay(60); // Zapis może potrwać kilkadziesiąt milisekund

  printf("EEPROM wypalony! Zegar zawsze wstanie z 64 Hz na CLKOUT.\r\n");
  fflush(stdout);
  // ------------------------------------------------------------*/

	// Wstępna konfiguracja sterownika DRV2605L
	const uint16_t DRV2605_ADDR = 0x5A << 1;

	HAL_GPIO_WritePin(GPIOB, DRV_EN_Pin, GPIO_PIN_SET);
  HAL_Delay(2);

  uint8_t drv_mode = 0x00; // Internal trigger
  HAL_I2C_Mem_Write(&hi2c1, DRV2605_ADDR, 0x01, 1, &drv_mode, 1, 100);

  uint8_t drv_lib = 0x01;  // Biblioteka nr 1 (dla silników ERM)
  HAL_I2C_Mem_Write(&hi2c1, DRV2605_ADDR, 0x03, 1, &drv_lib, 1, 100);

  uint8_t end_seq = 0x00;  // Zakończenie sekwencji pod adresem 0x05
  HAL_I2C_Mem_Write(&hi2c1, DRV2605_ADDR, 0x05, 1, &end_seq, 1, 100);

	// --- TEST SPI: BME280 ---
  // Odczyt z rejestru 0xD0. MSB (bit odczytu) = 1, wiec wysyłamy 0xD0.
  uint8_t bme_tx[2] = {0xD0, 0x00}; 
  uint8_t bme_rx[2] = {0};
  
  HAL_GPIO_WritePin(GPIOA, BME_CS_Pin, GPIO_PIN_RESET);
  HAL_SPI_TransmitReceive(&hspi1, bme_tx, bme_rx, 2, 100);
  HAL_GPIO_WritePin(GPIOA, BME_CS_Pin, GPIO_PIN_SET);
  
  uint8_t bme_id = bme_rx[1]; // BME280 zwraca dane w drugim bajcie

  // --- TEST SPI: BMA400 ---
  uint8_t bma_tx[3] = {0x80, 0x00, 0x00}; 
  uint8_t bma_rx[3] = {0};

  // 1. Twarde wymuszenie SPI (Zbocze narastające na CSB)
  HAL_GPIO_WritePin(GPIOA, BMA_CS_Pin, GPIO_PIN_RESET);
  HAL_Delay(2);
  HAL_GPIO_WritePin(GPIOA, BMA_CS_Pin, GPIO_PIN_SET);
  HAL_Delay(5);
  
  // 2. Ślepy odczyt (Pierwszy pakiet SPI po starcie jest ignorowany)
  HAL_GPIO_WritePin(GPIOA, BMA_CS_Pin, GPIO_PIN_RESET);
  HAL_SPI_TransmitReceive(&hspi1, bma_tx, bma_rx, 3, 100);
  HAL_GPIO_WritePin(GPIOA, BMA_CS_Pin, GPIO_PIN_SET);
  
  HAL_Delay(2);

  // 3. Właściwy odczyt ID (Adres + Dummy Byte + Data)
  HAL_GPIO_WritePin(GPIOA, BMA_CS_Pin, GPIO_PIN_RESET);
  HAL_SPI_TransmitReceive(&hspi1, bma_tx, bma_rx, 3, 100);
  HAL_GPIO_WritePin(GPIOA, BMA_CS_Pin, GPIO_PIN_SET);
  
  uint8_t bma_id = bma_rx[2]; // Właściwe dane są w TRZECIM bajcie!
  
  printf("Test SPI - BME280 ID: 0x%02X (Oczekiwane 0x60)\r\n", bme_id);
  printf("Test SPI - BMA400 ID: 0x%02X (Oczekiwane 0x90)\r\n", bma_id);

	// --- PROSTY START EKRANU SHARP ---
  printf("Inicjalizacja i czyszczenie ekranu Sharp...\r\n");
  fflush(stdout);

  HAL_GPIO_WritePin(GPIOB, DISP_EN_Pin, GPIO_PIN_SET);
  HAL_Delay(2); // Stare, sprawdzone opóźnienie
  
  HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin, GPIO_PIN_SET);
  
  // Komenda "All Clear" - dokładnie 2 bajty
  uint8_t clear_cmd[2] = {0x20, 0x00}; 
  HAL_SPI_Transmit(&hspi1, clear_cmd, 2, 100);
  
  HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin, GPIO_PIN_RESET);

  printf("Rysuje wzór testowy...\r\n");
  fflush(stdout);
  
  // Rysujemy szachownicę tylko raz, na samym starcie
  Sharp_Draw_Checkerboard();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		
		// --- OBSŁUGA PRZYCISKU 1 (Pojedyncze uderzenie) ---
      if (btn1_pressed == 1) {
          btn1_pressed = 0; // Opuszczamy flagę
          printf("Przycisk 1 -> Strong Click!\r\n");
					fflush(stdout);

          uint8_t effect = 1; // Identyfikator 1: Strong Click 100%
          HAL_I2C_Mem_Write(&hi2c1, DRV2605_ADDR, 0x04, 1, &effect, 1, 100); // Ładujemy efekt do sequencera
          
          uint8_t go = 0x01;
          HAL_I2C_Mem_Write(&hi2c1, DRV2605_ADDR, 0x0C, 1, &go, 1, 100); // STRZAŁ!
      }

      // --- OBSŁUGA PRZYCISKU 2 (Podwójne uderzenie) ---
      if (btn2_pressed == 1) {
          btn2_pressed = 0; // Opuszczamy flagę
          printf("Przycisk 2 -> światło!\r\n");
					fflush(stdout);
					backlight_state = !backlight_state;
					
					if (backlight_state) {
              // Ustawienie PWM na np. 10% (Zakres to 0-999 z konfiguracji Twojego TIM1)
              __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 100); 
              printf("Swiatlo WLACZONE\r\n");
          } else {
              // Wyłączenie światła
              __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0); 
              printf("Swiatlo WYLACZONE\r\n");
          }
          fflush(stdout);
      }

			static uint32_t last_read = 0;
      if (HAL_GetTick() - last_read > 1000) {
          last_read = HAL_GetTick();

          // 1. Odczyt LTR-303
          uint8_t ltr_data[4] = {0};
          HAL_I2C_Mem_Read(&hi2c1, LTR303_ADDR, 0x88, 1, ltr_data, 4, 100);
          uint16_t ch1 = (ltr_data[1] << 8) | ltr_data[0];
          uint16_t ch0 = (ltr_data[3] << 8) | ltr_data[2];
          (void)ch1;
          (void)ch0;

          // 2. Odczyt BME280 
          // Używamy bezpiecznej tablicy dla TX i RX
          uint8_t bme_tx[9] = {0xF7, 0,0,0,0,0,0,0,0};
          uint8_t bme_raw[9] = {0};
          HAL_GPIO_WritePin(GPIOA, BME_CS_Pin, GPIO_PIN_RESET);
          HAL_SPI_TransmitReceive(&hspi1, bme_tx, bme_raw, 9, 100);
          HAL_GPIO_WritePin(GPIOA, BME_CS_Pin, GPIO_PIN_SET);

          // 3. Odczyt BMA400 (POPRAWIONE)
          uint8_t bma_tx[7] = {0x04 | 0x80, 0, 0, 0, 0, 0, 0}; 
          uint8_t bma_rx[7] = {0}; 
          HAL_GPIO_WritePin(GPIOA, BMA_CS_Pin, GPIO_PIN_RESET);
          HAL_SPI_TransmitReceive(&hspi1, bma_tx, bma_rx, 7, 100);
          HAL_GPIO_WritePin(GPIOA, BMA_CS_Pin, GPIO_PIN_SET);

          // 4. Odczyt czasu z RV-3028 
          uint8_t rtc_time[3] = {0};
          HAL_I2C_Mem_Read(&hi2c1, RV3028_ADDR, 0x00, 1, rtc_time, 3, 100);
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
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV1;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.LowPowerAutoPowerOff = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.SamplingTimeCommon1 = ADC_SAMPLETIME_1CYCLE_5;
  hadc1.Init.SamplingTimeCommon2 = ADC_SAMPLETIME_1CYCLE_5;
  hadc1.Init.OversamplingMode = DISABLE;
  hadc1.Init.TriggerFrequencyMode = ADC_TRIGGER_FREQ_HIGH;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_VREFINT;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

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
  hi2c1.Init.Timing = 0x00000E14;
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
  * @brief LPTIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_LPTIM1_Init(void)
{

  /* USER CODE BEGIN LPTIM1_Init 0 */

  /* USER CODE END LPTIM1_Init 0 */

  /* USER CODE BEGIN LPTIM1_Init 1 */

  /* USER CODE END LPTIM1_Init 1 */
  hlptim1.Instance = LPTIM1;
  hlptim1.Init.Clock.Source = LPTIM_CLOCKSOURCE_APBCLOCK_LPOSC;
  hlptim1.Init.Clock.Prescaler = LPTIM_PRESCALER_DIV1;
  hlptim1.Init.Trigger.Source = LPTIM_TRIGSOURCE_SOFTWARE;
  hlptim1.Init.Period = 65535;
  hlptim1.Init.UpdateMode = LPTIM_UPDATE_IMMEDIATE;
  hlptim1.Init.CounterSource = LPTIM_COUNTERSOURCE_INTERNAL;
  hlptim1.Init.Input1Source = LPTIM_INPUT1SOURCE_GPIO;
  hlptim1.Init.Input2Source = LPTIM_INPUT2SOURCE_GPIO;
  hlptim1.Init.RepetitionCounter = 0;
  if (HAL_LPTIM_Init(&hlptim1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN LPTIM1_Init 2 */

  /* USER CODE END LPTIM1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 3;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 999;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.BreakFilter = 0;
  sBreakDeadTimeConfig.BreakAFMode = TIM_BREAK_AFMODE_INPUT;
  sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
  sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
  sBreakDeadTimeConfig.Break2Filter = 0;
  sBreakDeadTimeConfig.Break2AFMode = TIM_BREAK_AFMODE_INPUT;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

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
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_HalfDuplex_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, BMA_CS_Pin|BME_CS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, DRV_EN_Pin|LCD_CS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(DISP_EN_GPIO_Port, DISP_EN_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : PC14 PC15 */
  GPIO_InitStruct.Pin = GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PF2 PF3 */
  GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  /*Configure GPIO pins : PA0 PA15 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : BMA_INT2_Pin BMA_INT1_Pin */
  GPIO_InitStruct.Pin = BMA_INT2_Pin|BMA_INT1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : BMA_CS_Pin BME_CS_Pin */
  GPIO_InitStruct.Pin = BMA_CS_Pin|BME_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : SW2_INT_Pin SW1_INT_Pin */
  GPIO_InitStruct.Pin = SW2_INT_Pin|SW1_INT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : LTR_INT_Pin CLK_INT_Pin */
  GPIO_InitStruct.Pin = LTR_INT_Pin|CLK_INT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : DRV_EN_Pin DISP_EN_Pin LCD_CS_Pin */
  GPIO_InitStruct.Pin = DRV_EN_Pin|DISP_EN_Pin|LCD_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB5 */
  GPIO_InitStruct.Pin = GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI0_1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI0_1_IRQn);

  HAL_NVIC_SetPriority(EXTI2_3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI2_3_IRQn);

  HAL_NVIC_SetPriority(EXTI4_15_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI4_15_IRQn);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin)
{
    // Sprawdzamy, który guzik wywołał przerwanie i ustawiamy odpowiednią flagę
    if (GPIO_Pin == SW1_INT_Pin) {
        btn1_pressed = 1;
    } 
    else if (GPIO_Pin == SW2_INT_Pin) {
        btn2_pressed = 1;
    }
}

int _write(int file, char *ptr, int len) {
    // Wysyłanie znaków przez USART1 (Twój pin PB6)
    HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, HAL_MAX_DELAY);
    return len;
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
