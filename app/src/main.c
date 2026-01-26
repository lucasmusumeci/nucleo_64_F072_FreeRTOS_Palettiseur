/*
 * main.c
 *
 *  Created on: Feb 19, 2025
 *      Author: lucas
 */

// Main function
#include "main.h"

#define PUB_TABLE_SIZE 10

// Global variables
uint8_t	rx_dma_buffer[FRAME_LENGTH];
uint8_t	tx_dma_buffer[SIZE_TX_BUFFER];

// Static functions
static void SystemClock_Config(void);

// FreeRTOS tasks
void vTaskWrite					(void *pvParameters);
xTaskHandle 					vTaskWrite_handle;
void vTaskRead					(void *pvParameters);
xTaskHandle 					vTaskRead_handle;
void vTask_Distribution_Cartons	(void *pvParameters);
xTaskHandle 					vTask_Distribution_Cartons_handle;
void vTask2 	(void *pvParameters);
xTaskHandle 	vTask2_handle;

// Kernel objects
xQueueHandle	 xCommandQueue;
xQueueHandle	 xSubscribeQueue;
xSemaphoreHandle xSem_DMA_TX_TC;

// Main function
int main()
{
	// Configure System Clock
	SystemClock_Config();

	// Initialize LED & Button pin
	BSP_LED_Init();
	BSP_PB_Init();

	// Initialize Debug Console
	BSP_Console_Init();
	my_printf("SYSCLK = %d Hz\r\n", SystemCoreClock);

	// Wait here for user button
	while(BSP_PB_GetState() == 0);

	// Start Trace Recording
	xTraceEnable(TRC_START);	// <- Recorder starts now

    // Create Queue
	xCommandQueue = xQueueCreate(COMMAND_QUEUE_SIZE, sizeof(out_message_t));
	xSubscribeQueue = xQueueCreate(SUBSCRIBE_QUEUE_SIZE, sizeof(subscribe_message_t));
	// Create Semaphore object
	xSem_DMA_TX_TC  = xSemaphoreCreateBinary();

	// Give a nice name to the Semaphore in the trace recorder
	vTraceSetSemaphoreName(xSem_DMA_TX_TC, "xSEM_DMA_TX_TC");
	vTraceSetQueueName(xCommandQueue, "Command Queue");
	vTraceSetQueueName(xSubscribeQueue, "Subscribe Queue");

	// Create Tasks
	xTaskCreate(vTaskWrite, "Task_Write", 64, NULL, 4, &vTaskWrite_handle);
	xTaskCreate(vTaskRead, "Task_Read", 64, NULL, 3, &vTaskRead_handle);
	xTaskCreate(vTask_Distribution_Cartons, "Task Distribution Cartons", 64, NULL, 1, &vTask_Distribution_Cartons_handle);
	//xTaskCreate(vTask2, "Task_2", 65, NULL, 1, &vTask2_handle);

	// Start the Scheduler
	vTaskStartScheduler();


	while(1)
	{
		// The program should never be here...
	}
}

void vTaskWrite (void *pvParameters)
{
	out_message_t msg;
	uint32_t actuators_state = 0x00000000;

	// Set priority level 5 for USART2 interrupt
	NVIC_SetPriority(DMA1_Channel4_5_6_7_IRQn, configMAX_API_CALL_INTERRUPT_PRIORITY);

	// Enable USART2 interrupts
	NVIC_EnableIRQ(DMA1_Channel4_5_6_7_IRQn);

	while(1)
	{
		xQueueReceive(xCommandQueue, &msg, portMAX_DELAY);

		uint32_t nbrChar = 0;
		if(msg[0] == TAG_ACTUATORS) // Command message
		{
			nbrChar = FRAME_LENGTH_ACT;
			// Prepare TX DMA buffer
			FACTORY_IO_Actuators_Set(msg, &actuators_state);
		}
		else // Console message
		{
			for(uint8_t i=0 ; i<SIZE_TX_BUFFER ; i++)
			{
				tx_dma_buffer[i] = msg[i];

				if(msg[i]=='\0')
				{
					// Set Memory Buffer size for console message (DO NOT SEND '\0')
					nbrChar = i;
					break;
				}
			}
		}

		// Set Memory Buffer size (Temporary)
		DMA1_Channel4->CNDTR = nbrChar;
		// Enable DMA1 Channel 4 (Temporary)
		DMA1_Channel4->CCR |= DMA_CCR_EN;
		// Enable USART2 DMA Request on TX (Temporary)
		USART2->CR3 |= USART_CR3_DMAT;

		xSemaphoreTake(xSem_DMA_TX_TC, portMAX_DELAY);

		// Disable DMA1 Channel 4
		DMA1_Channel4->CCR &= ~DMA_CCR_EN;
		// Disable USART2 DMA Request on TX
		USART2->CR3 &= ~USART_CR3_DMAT;
	}
}

void vTaskRead (void * pvParameters)
{
	// Always the same so we can instanciate it here
	update_message_t update_buffer = {TAG_ACTUATORS, '\n'};
	subscribe_message_t sub_msg;
	subscribe_message_t tab_msg[PUB_TABLE_SIZE] = {0};

	//out_message_t msg_print;

	portBASE_TYPE   xStatus;

	portTickType	xLastWakeTime;
	xLastWakeTime = xTaskGetTickCount();

	uint8_t index_empty = 0;

	while(1)
	{
		// Send update command to FACTORY_IO (not sure if usefull)
		xQueueSendToBack(xCommandQueue, &update_buffer, 0);

		xStatus = xQueueReceive(xSubscribeQueue, &sub_msg, 0);

		if (xStatus == pdPASS)
		{
			uint8_t msg_in_tab = 0;
			for (int i=0 ; i<PUB_TABLE_SIZE ; i++)
			{
				if (sub_msg.vTask_handle == tab_msg[i].vTask_handle
						&& sub_msg.sensor_msk == tab_msg[i].sensor_msk
						&& sub_msg.sensor_state == tab_msg[i].sensor_state) msg_in_tab = 1;
				else if (tab_msg[i].vTask_handle == 0 && i<index_empty) index_empty = i;
			}

			if (!msg_in_tab)
			{
				if (index_empty < PUB_TABLE_SIZE)
				{
					tab_msg[index_empty] = sub_msg;
					index_empty = PUB_TABLE_SIZE; // Taille tab_msg => Plein
				}
			}
		}

		for (int i=0 ; i<PUB_TABLE_SIZE ; i++)
		{
			if(FACTORY_IO_Sensors_State_Received() && tab_msg[i].vTask_handle && (FACTORY_IO_Sensor_Get(tab_msg[i].sensor_msk) == (tab_msg[i].sensor_state & tab_msg[i].sensor_msk) ) )
			{
				xTaskNotifyGive(tab_msg[i].vTask_handle);
				tab_msg[i].vTask_handle = 0;
				tab_msg[i].sensor_msk = 0x00000000;
				tab_msg[i].sensor_state = 0x00000000;
			}
		}

		vTaskDelayUntil(&xLastWakeTime, 100);
	}
}

/*
 * vTask_Exemple
 */
/*
void vTask_Exemple (void *pvParameters)
{
	uint32_t values, msk;
	com_message_t command;
	subscribe_message_t sub_msg;
	sub_msg.vTask_handle = vTask1_handle;

	while(1)
	{
		// Prepare cmd
		msk = 0x00000001;
		values = 0x00000001;
		FACTORY_IO_Prepare_Queue_Msg(msk, values, command);
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Subscribe
		sub_msg.sensor_msk =   0x00000002;
		sub_msg.sensor_state = 0x00000000;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

		// Prepare cmd
		msk = 0x00000001;
		values = 0x00000000;
		FACTORY_IO_Prepare_Queue_Msg(msk, values, command);
		xQueueSendToBack(xCommandQueue, &command, 0);

		sub_msg.sensor_msk =   0x00000002;
		sub_msg.sensor_state = 0x00000002;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);


	}
}
*/

/*
 *	vTask_Distribution_Cartons
 */
void vTask_Distribution_Cartons (void *pvParameters)
{
	uint32_t values, msk;
	com_message_t command;
	subscribe_message_t sub_msg;
	sub_msg.vTask_handle = vTask_Distribution_Cartons_handle;

	while(1)
	{
		// Prepare cmd
		msk = 0x00000001;
		values = 0x00000001;
		FACTORY_IO_Prepare_CommandQueue_Msg(msk, values, command);
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Subscribe
		sub_msg.sensor_msk =   0x00000002;
		sub_msg.sensor_state = 0x00000000;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

		// Prepare cmd
		msk = 0x00000001;
		values = 0x00000000;
		FACTORY_IO_Prepare_CommandQueue_Msg(msk, values, command);
		xQueueSendToBack(xCommandQueue, &command, 0);

		sub_msg.sensor_msk =   0x00000002;
		sub_msg.sensor_state = 0x00000002;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);


	}
}
/*
 *	Task2 sends a command to TaskWrite every 1s
 */
/*
void vTask2 (void *pvParameters)
{
	//uint32_t values, msk;
	//com_message_t buffer;

	while(1)
	{
		// Prepare cmd
		msk = 0x00000001;
		values = 0x00000001;
		FACTORY_IO_Prepare_Queue_Msg(msk, values, buffer);
		xQueueSendToBack(xComQueue, &buffer, 0);
		vTaskDelay(1000);
		msk = 0x00000001;
		values = 0x00000000;
		// Make sure that previous buffer has been read by vTaskWritte (overwritting at address) !!!
		// Otherwise use different buffer
		FACTORY_IO_Prepare_Queue_Msg(msk, values, buffer);
		xQueueSendToBack(xComQueue, &buffer, 0);
		vTaskDelay(1000);
		msk = 0x00000000;
		values = 0x00000001;
		FACTORY_IO_Prepare_Queue_Msg(msk, values, buffer);
		xQueueSendToBack(xComQueue, &buffer, 0);
		vTaskDelay(1000);
	}
}
*/

/*
 * Clock configuration for the Nucleo STM32F072RB board
 * HSE input Bypass Mode            -> 8MHz
 * SYSCLK, AHB, APB1                -> 48MHz
 * PA8 as MCO with /16 prescaler    -> 3MHz
 */

static void SystemClock_Config()
{
	uint32_t	HSE_Status;
	uint32_t	PLL_Status;
	uint32_t	SW_Status;
	uint32_t	timeout = 0;
	timeout = 1000000;

	// Start HSE in Bypass Mode
	RCC->CR |= RCC_CR_HSEBYP;
	RCC->CR |= RCC_CR_HSEON;

	// Wait until HSE is ready
	do
	{
		HSE_Status = RCC->CR & RCC_CR_HSERDY_Msk;
		timeout--;
	} while ((HSE_Status == 0) && (timeout > 0));

	// Select HSE as PLL input source
	RCC->CFGR &= ~RCC_CFGR_PLLSRC_Msk;
	RCC->CFGR |= (0x02 <<RCC_CFGR_PLLSRC_Pos);

	// Set PLL PREDIV to /1
	RCC->CFGR2 = 0x00000000;

	// Set PLL MUL to x6
	RCC->CFGR &= ~RCC_CFGR_PLLMUL_Msk;
	RCC->CFGR |= (0x04 <<RCC_CFGR_PLLMUL_Pos);

	// Enable the main PLL
	RCC-> CR |= RCC_CR_PLLON;
	// Wait until PLL is ready
	do
	{
		PLL_Status = RCC->CR & RCC_CR_PLLRDY_Msk;
		timeout--;
	} while ((PLL_Status == 0) && (timeout > 0));

	// Set AHB prescaler to /1
	RCC->CFGR &= ~RCC_CFGR_HPRE_Msk;
	RCC->CFGR |= RCC_CFGR_HPRE_DIV1;

	//Set APB1 prescaler to /1
	RCC->CFGR &= ~RCC_CFGR_PPRE_Msk;
	RCC->CFGR |= RCC_CFGR_PPRE_DIV1;

	// Enable FLASH Prefetch Buffer and set Flash Latency
	FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY;

	// Select the main PLL as system clock source
	RCC->CFGR &= ~RCC_CFGR_SW;
	RCC->CFGR |= RCC_CFGR_SW_PLL;

	// Wait until PLL becomes main switch input
	do
	{
		SW_Status = (RCC->CFGR & RCC_CFGR_SWS_Msk);
		timeout--;
	} while ((SW_Status != RCC_CFGR_SWS_PLL) && (timeout > 0));

	// Update SystemCoreClock global variable
	SystemCoreClockUpdate();
}

