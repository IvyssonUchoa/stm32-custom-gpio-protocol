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

#include "main.h"
#include "stdio.h"


/* typedef -----------------------------------------------------------*/
#define TEMPO_BIT 20  //Duração de um bit em microsegundos
#define NUM_BITS  8   //Tamanho do pacote de dados (8 bits)

// Pino_TX_Pin = Output (PC4)
// Pino_RX_Pin = Imput EXTI (PC5)

/* variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim2;
UART_HandleTypeDef huart2;

volatile int flag = 0; // indica se está receebendo ou não os dados
volatile int dado_recebido; //Guarda o valor recebido mais recente


/* function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART2_UART_Init(void);

void envia_byte(uint8_t); 
uint8_t recebe_byte(void);
void Delay_us(uint16_t us);


/* main ---------------------------------------------------------*/
int _write(int file, char *ptr, int len) {
  // Receber os dados do printf e enviar pela UART
    HAL_UART_Transmit(&huart2, (uint8_t*)ptr, len, HAL_MAX_DELAY);
    return len;
}

/**
  * @brief  The application entry point.
  * @retval int
  */

int main(void)
{  
  HAL_Init();
  SystemClock_Config();

  MX_GPIO_Init();
  MX_TIM2_Init();
  MX_USART2_UART_Init();
 
  HAL_TIM_Base_Start(&htim2); 


  printf("Sistema iniciado\r\n");

  while (1)
  {
	  // Envio de dados
	  if (HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET) { // Verifica se o botão de transmissão foi prsssionado
      
		  HAL_Delay(50); // debounce

		  if (HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET) {
        
        // realiza a transmissão de 100 bytes para a outra placa
			  for (uint8_t valor = 100; valor; valor --){
				  envia_byte(valor);
				  printf("enviado %d\r\n", valor);

				  HAL_Delay(50); // intervalo para facilitar visualização no terminal
			  }

			  while(HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET); // espera soltar o botão
		  }
	  }

	  // Recepção de dados
	  if (flag == 1){
      // Se tiver recebido dados da outra placa, imprime o valor no terminal
		  printf("recebido %d\r\n", dado_recebido);

      // Altera a flag para voltar a receber
		  flag = 0;
	  }
  }
}

/* Funções auxiliares ---------------------------------------------------------*/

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
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 180;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 89;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 10000;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(Pino_TX_GPIO_Port, Pino_TX_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : Pino_TX_Pin */
  GPIO_InitStruct.Pin = Pino_TX_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(Pino_TX_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : Pino_RX_Pin */
  GPIO_InitStruct.Pin = Pino_RX_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(Pino_RX_GPIO_Port, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
}


void Delay_us(uint16_t us){
  // Função que cria um delay em microssegundos usando o Timer 2
    __HAL_TIM_SET_COUNTER(&htim2, 0);
    while(__HAL_TIM_GET_COUNTER(&htim2) < us);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin){
  // Interrupção responsável por detectar o início da recepção de dados (Start Bit)
  // Após a detecção do start bit, inicia a leitura dos dados através do "recebe_byte()"

  // Desabilita a interrução temporariamente para evitar conflito com os dados recebidos
	HAL_NVIC_DisableIRQ(EXTI9_5_IRQn);

	if (GPIO_Pin == Pino_RX_Pin && flag == 0){ //Verifica se está em modo de recepção
		dado_recebido = recebe_byte();
		flag = 1;
	}

	// Limpa qualquer interrupção pendente gerada pelo ruído/dados
	__HAL_GPIO_EXTI_CLEAR_IT(Pino_RX_Pin);

	// Reabilita a interrupção para aguardar o próximo Start Bit
	HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
}

uint8_t recebe_byte(void){
  // Função responsável pela leitura dos dados recebidos através do pino RX (PC5)
  // A leitura é sincronizada com a transmissão através do start bit e da duração do tempo de bit
  // Para estabilidade, a leitura de cada bit é feita no meio do pulso de cada bit
  // Retorna um byte (uint9_t) contendo o valor recebido ou 0 em caso de erro

    uint8_t dado = 0;

    Delay_us(TEMPO_BIT/2);

    if (HAL_GPIO_ReadPin(Pino_RX_GPIO_Port, Pino_RX_Pin) == GPIO_PIN_RESET){ // Verifica o start bit novamente

        for(uint8_t i = NUM_BITS; i; --i){ // Faz a leitura de cada um dos bits
            Delay_us(TEMPO_BIT);
            dado >>= 1;

          if (HAL_GPIO_ReadPin(Pino_RX_GPIO_Port, Pino_RX_Pin) == GPIO_PIN_SET){ // Se receber bit 1
            dado |= (1 << (NUM_BITS-1));
          } else {
            dado &= ~(1 << (NUM_BITS-1));
          }
        }

        Delay_us(TEMPO_BIT);

        if (HAL_GPIO_ReadPin(Pino_RX_GPIO_Port, Pino_RX_Pin) == GPIO_PIN_SET){ // Verifica stop bit (nível alto)

        Delay_us(TEMPO_BIT/2);
        return dado;

		} else {
			Delay_us(TEMPO_BIT/2);
			return 0;
		}
    }

    Delay_us(TEMPO_BIT/2);
    return 0;
}

void envia_byte(uint8_t dado){
  // Função responsável pela transmissão de dados através do pino TX (PC4)
  // Realiza a transmissão bit a bit, iniciando pelo start bit para sincronizar a recepção
  
    HAL_GPIO_WritePin(Pino_TX_GPIO_Port, Pino_TX_Pin, GPIO_PIN_RESET); // Start bit (nível baixo)
    Delay_us(TEMPO_BIT);

    for(uint8_t i = NUM_BITS; i; --i){ // transmite bit a bit do dado
    	HAL_GPIO_WritePin(Pino_TX_GPIO_Port, Pino_TX_Pin, (dado & 1) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        Delay_us(TEMPO_BIT);
        dado >>= 1;
    }

    HAL_GPIO_WritePin(Pino_TX_GPIO_Port, Pino_TX_Pin, GPIO_PIN_SET); // Stop bit (nível alto)
    Delay_us(TEMPO_BIT);
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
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
