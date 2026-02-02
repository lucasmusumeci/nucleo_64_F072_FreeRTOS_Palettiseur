/*
 * main.c
 *
 *  Created on: Feb 19, 2025
 *      Author: lucas
 */

// Main function
#include "main.h"

#define PUB_TABLE_SIZE 10

// Notification slots defines
#define NOTIF_SLOT_FROM_READ 										0
#define NOTIF_SLOT_WRITE_FROM_DMA_TX_TC								0
// Task Distribution Cartons
#define NOTIF_SLOT_DISTRIBUTION_CARTON_FROM_BLOQUEUR 				1
// Task Bloqueur
#define NOTIF_SLOT_BLOQUEUR_FROM_POUSSOIR							1
// Task Poussoir
#define NOTIF_SLOT_POUSSOIR_FROM_BLOQUEUR 							1
#define NOTIF_SLOT_POUSSOIR_FROM_PORTE								2
// Task Porte
#define NOTIF_SLOT_PORTE_FROM_POUSSOIR								1
#define NOTIF_SLOT_PORTE_FROM_ASCENSEUR								2
// Task Ascenseur
#define NOTIF_SLOT_ASCENSEUR_FROM_PORTE								1
#define NOTIF_SLOT_ASCENSEUR_FROM_CHARGEMENT_PALETTES				2
// Task Chargement Palettes
#define NOTIF_SLOT_CHARGEMENT_PALETTES_FROM_ASCENSEUR				1
// Task Distribution Palettes
#define NOTIF_SLOT_DISTRIBUTION_PALETTES_FROM_CHARGEMENT_PALETTES	1

// Global variables
uint8_t	rx_dma_buffer[FRAME_LENGTH];
uint8_t	tx_dma_buffer[FRAME_LENGTH_ACT];

// Static functions
static void SystemClock_Config(void);

// FreeRTOS tasks
void vTaskWrite						(void *pvParameters);
xTaskHandle 						vTaskWrite_handle;
void vTaskRead						(void *pvParameters);
xTaskHandle 						vTaskRead_handle;
void vTask_Distribution_Cartons		(void *pvParameters);
xTaskHandle 						vTask_Distribution_Cartons_handle;
void vTask_Bloqueur					(void *pvParameters);
xTaskHandle 						vTask_Bloqueur_handle;
void vTask_Poussoir					(void *pvParameters);
xTaskHandle 						vTask_Poussoir_handle;
void vTask_Porte					(void *pvParameters);
xTaskHandle 						vTask_Porte_handle;
void vTask_Ascenseur				(void *pvParameters);
xTaskHandle 						vTask_Ascenseur_handle;
void vTask_Chargement_Palettes		(void *pvParameters);
xTaskHandle 						vTask_Chargement_Palettes_handle;
void vTask_Distribution_Palettes	(void *pvParameters);
xTaskHandle 						vTask_Distribution_Palettes_handle;


// Kernel objects
xQueueHandle	 xCommandQueue;
xQueueHandle	 xSubscribeQueue;

// Main function
int main()
{
	// Configure System Clock
	//SystemClock_Config();

	// Initialize LED & Button pin
	BSP_LED_Init();
	BSP_PB_Init();

	// Initialize Debug Console
	BSP_Console_Init();
	my_printf("SYSCLK = %d Hz\r\n", SystemCoreClock);

	// Wait here for user button
	while(BSP_PB_GetState() == 0);

	// Adjust Systick prescaler before Tracing starts
	// Not doing this produces wrong time scale in Tracealyzer
	//SysTick_Config(SystemCoreClock/1000);

	// Start Trace Recording
	//xTraceEnable(TRC_START);

    // Create Queue
	xCommandQueue = xQueueCreate(COMMAND_QUEUE_SIZE, sizeof(com_message_t));
	xSubscribeQueue = xQueueCreate(SUBSCRIBE_QUEUE_SIZE, sizeof(subscribe_message_t));

	// Give a nice names in the trace recorder
	//vTraceSetQueueName(xCommandQueue, "Command Q");
	//vTraceSetQueueName(xSubscribeQueue, "Subscribe Q");

	// Create Tasks
	xTaskCreate(vTaskWrite, "Write", 96, NULL, 8, &vTaskWrite_handle);
	xTaskCreate(vTaskRead, "Read", 128, NULL, 9, &vTaskRead_handle);
	xTaskCreate(vTask_Distribution_Cartons, "DistriCartons", 96, NULL, 3, &vTask_Distribution_Cartons_handle);
	xTaskCreate(vTask_Bloqueur, "Bloqueur", 96, NULL, 4, &vTask_Bloqueur_handle);
	xTaskCreate(vTask_Poussoir, "Poussoir", 96, NULL, 5, &vTask_Poussoir_handle);
	xTaskCreate(vTask_Porte, "Porte", 96, NULL, 7, &vTask_Porte_handle);
	xTaskCreate(vTask_Ascenseur, "Ascenseur", 96, NULL, 6, &vTask_Ascenseur_handle);
	xTaskCreate(vTask_Chargement_Palettes, "ChargePalettes", 96, NULL, 2, &vTask_Chargement_Palettes_handle);
	xTaskCreate(vTask_Distribution_Palettes, "DistriPalettes", 96, NULL, 1, &vTask_Distribution_Palettes_handle);

	// Start the Scheduler
	vTaskStartScheduler();


	while(1)
	{
		// The program should never be here...
	}
}

void vTaskWrite (void *pvParameters)
{
	com_message_t msg;
	uint32_t actuators_state = 0x00000000;

	// Set priority level 5 for USART2 interrupt
	NVIC_SetPriority(DMA1_Channel4_5_6_7_IRQn, configMAX_API_CALL_INTERRUPT_PRIORITY);

	// Enable USART2 interrupts
	NVIC_EnableIRQ(DMA1_Channel4_5_6_7_IRQn);

	while(1)
	{
		xQueueReceive(xCommandQueue, &msg, portMAX_DELAY);

		uint32_t nbrChar = 0;
		if(msg.tag == TAG_ACTUATORS) // Command message
		{
			nbrChar = FRAME_LENGTH_ACT;
			// Prepare TX DMA buffer
			FACTORY_IO_Actuators_Set(&msg, &actuators_state);
		}
		else if(msg.tag == TAG_UPDATE) // Update message
		{
			tx_dma_buffer[0] = TAG_UPDATE;
			tx_dma_buffer[1] = '\n';
			nbrChar = 2;
		}

		// Set Memory Buffer size (Temporary)
		DMA1_Channel4->CNDTR = nbrChar;
		// Enable DMA1 Channel 4 (Temporary)
		DMA1_Channel4->CCR |= DMA_CCR_EN;
		// Enable USART2 DMA Request on TX (Temporary)
		USART2->CR3 |= USART_CR3_DMAT;

		ulTaskNotifyTakeIndexed(NOTIF_SLOT_WRITE_FROM_DMA_TX_TC, pdTRUE, portMAX_DELAY);

		// Disable DMA1 Channel 4
		DMA1_Channel4->CCR &= ~DMA_CCR_EN;
		// Disable USART2 DMA Request on TX
		USART2->CR3 &= ~USART_CR3_DMAT;
	}
}

void vTaskRead (void * pvParameters)
{
	com_message_t update_buffer;
	update_buffer.tag = TAG_UPDATE;
	subscribe_message_t sub_msg;
	subscribe_message_t tab_msg[PUB_TABLE_SIZE] = {0};

	portBASE_TYPE   xStatus;

	portTickType	xLastWakeTime;
	xLastWakeTime = xTaskGetTickCount();

	uint8_t index_add_msg;

	while(1)
	{
		// Send update command to FACTORY_IO (not sure if usefull)
		xQueueSendToBack(xCommandQueue, &update_buffer, 0);

		xStatus = xQueueReceive(xSubscribeQueue, &sub_msg, 0);

		if (xStatus == pdPASS)
		{
			index_add_msg = PUB_TABLE_SIZE; // index == PUB_TABLE_MSG <=> Plein
			for ( uint8_t i=0 ; i<PUB_TABLE_SIZE ; i++ )
			{
				// If we find a entry from same task and same msk we replace it by the new one
				if (sub_msg.vTask_handle == tab_msg[i].vTask_handle && sub_msg.sensor_msk == tab_msg[i].sensor_msk)
				{
					index_add_msg = i;
				}
				// Else We find the first empty slot
				else if (tab_msg[i].vTask_handle == 0 && index_add_msg == PUB_TABLE_SIZE)
				{
					index_add_msg = i;
				}
			}

			// If a slot was found, we add the msg
			if (index_add_msg < PUB_TABLE_SIZE)
			{
				tab_msg[index_add_msg] = sub_msg;
			}

		}

		for ( uint8_t i=0 ; i<PUB_TABLE_SIZE ; i++ )
		{

			if(FACTORY_IO_Sensors_State_Received() && tab_msg[i].vTask_handle && ((FACTORY_IO_Sensor_Get(tab_msg[i].sensor_msk) == (tab_msg[i].sensor_state & tab_msg[i].sensor_msk)) ) )
			{
				xTaskNotifyGiveIndexed(tab_msg[i].vTask_handle, NOTIF_SLOT_FROM_READ);
				tab_msg[i].vTask_handle = 0;
				tab_msg[i].sensor_msk   = 0x00000000;
				tab_msg[i].sensor_state = 0x00000000;
			}
		}

		vTaskDelayUntil(&xLastWakeTime, 100/portTICK_RATE_MS);
	}
}

/*
 *	vTask_Distribution_Cartons
 */
void vTask_Distribution_Cartons (void *pvParameters)
{
	com_message_t command;
	command.tag = TAG_ACTUATORS;
	subscribe_message_t sub_msg;
	sub_msg.vTask_handle = vTask_Distribution_Cartons_handle;

	// Enable all conveyers
	command.msk    = Tapis_Carton_vers_Palettiseur_MSK | Tapis_Distribution_Cartons_MSK | Charger_Palettiseur_MSK;
	command.values = Tapis_Carton_vers_Palettiseur_ON  | Tapis_Distribution_Cartons_ON  | Charger_Palettiseur_ON ;
	xQueueSendToBack(xCommandQueue, &command, 0);

	while(1)
	{
		// Enable Distribution carton
		command.msk    = Distribution_Cartons_MSK;
		command.values = Distribution_Cartons_ON;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Count 2 boxes
		sub_msg.sensor_msk = Carton_Distribue_MSK;
		for( uint8_t i=0 ; i<2 ; i++ )
		{
			sub_msg.sensor_state = Carton_Distribue_OFF;
			xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
			ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);
			sub_msg.sensor_state = Carton_Distribue_ON;
			xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
			ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);
		}

		// Disable Distribution carton
		command.msk    = Distribution_Cartons_MSK;
		command.values = Distribution_Cartons_OFF;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for Notif Bloqueur
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_DISTRIBUTION_CARTON_FROM_BLOQUEUR, pdTRUE, portMAX_DELAY);
	}
}

/*
 *	vTask_Bloqueur
 */
void vTask_Bloqueur (void *pvParameters)
{
	com_message_t command;
	command.tag = TAG_ACTUATORS;
	subscribe_message_t sub_msg;
	sub_msg.vTask_handle = vTask_Bloqueur_handle;

	while(1)
	{
		// Enable Bloqueur
		command.msk    = Blocage_Entree_Palettiseur_MSK;
		command.values = Blocage_Entree_Palettiseur_ON;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Count 2 boxes
		sub_msg.sensor_msk = Entree_Palettiseur_MSK;

		sub_msg.sensor_state = Entree_Palettiseur_OFF;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);
		sub_msg.sensor_state = Entree_Palettiseur_ON;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);
		sub_msg.sensor_state = Entree_Palettiseur_OFF;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);

		// Wait for Notif Poussoir
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_BLOQUEUR_FROM_POUSSOIR, pdTRUE, portMAX_DELAY);

		// Disable Bloqueur
		command.msk    = Blocage_Entree_Palettiseur_MSK;
		command.values = Blocage_Entree_Palettiseur_OFF;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for boxes to pass and notify
		vTaskDelay(3000/portTICK_RATE_MS);
		xTaskNotifyGiveIndexed(vTask_Distribution_Cartons_handle, NOTIF_SLOT_DISTRIBUTION_CARTON_FROM_BLOQUEUR);
		xTaskNotifyGiveIndexed(vTask_Poussoir_handle, NOTIF_SLOT_POUSSOIR_FROM_BLOQUEUR);
	}
}

/*
 *	vTask_Poussoir
 */
void vTask_Poussoir (void *pvParameters)
{
	com_message_t command;
	command.tag = TAG_ACTUATORS;
	subscribe_message_t sub_msg;
	sub_msg.vTask_handle = vTask_Poussoir_handle;

	while(1)
	{
		// Wait for Notif Porte
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_POUSSOIR_FROM_PORTE, pdTRUE, portMAX_DELAY);

		for( uint8_t i=0 ; i<3 ; i++ )
		{
			// Disable Poussoir
			command.msk    = Poussoir_MSK;
			command.values = Poussoir_OFF;
			xQueueSendToBack(xCommandQueue, &command, 0);

			// Wait for Limite_Poussoir ON
			sub_msg.sensor_msk = Limite_Poussoir_MSK;
			sub_msg.sensor_state = Limite_Poussoir_ON;
			xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
			ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);

			// Notify Bloqueur
			xTaskNotifyGiveIndexed(vTask_Bloqueur_handle, NOTIF_SLOT_BLOQUEUR_FROM_POUSSOIR);

			// Wait for Bloqueur Notif
			ulTaskNotifyTakeIndexed(NOTIF_SLOT_POUSSOIR_FROM_BLOQUEUR, pdTRUE, portMAX_DELAY);

			// Enable Poussoir
			command.msk    = Poussoir_MSK;
			command.values = Poussoir_ON;
			xQueueSendToBack(xCommandQueue, &command, 0);

			// Wait for Limite_Poussoir OFF
			sub_msg.sensor_msk = Limite_Poussoir_MSK;
			sub_msg.sensor_state = Limite_Poussoir_OFF;
			xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
			ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, 500); // small timeout in case we miss the event
			// Wait for Limite_Poussoir ON
			sub_msg.sensor_msk = Limite_Poussoir_MSK;
			sub_msg.sensor_state = Limite_Poussoir_ON;
			xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
			ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);
		}

		// Notify Porte
		xTaskNotifyGiveIndexed(vTask_Porte_handle, NOTIF_SLOT_PORTE_FROM_POUSSOIR);
	}
}

/*
 *	vTask_Porte
 */
void vTask_Porte (void *pvParameters)
{
	com_message_t command;
	command.tag = TAG_ACTUATORS;
	subscribe_message_t sub_msg;
	sub_msg.vTask_handle = vTask_Porte_handle;

	while(1)
	{
		// Disable Clamp
		command.msk    = Clamp_MSK;
		command.values = Clamp_OFF;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Disable Porte
		command.msk    = Porte_MSK;
		command.values = Porte_OFF;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for Limite Porte OFF
		sub_msg.sensor_msk = Limite_Porte_MSK;
		sub_msg.sensor_state = Limite_Porte_OFF;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, 500); // Small delay if we miss the event
		// Wait for Limite Porte ON
		sub_msg.sensor_msk = Limite_Porte_MSK;
		sub_msg.sensor_state = Limite_Porte_ON;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);

		// Notify Poussoir
		xTaskNotifyGiveIndexed(vTask_Poussoir_handle, NOTIF_SLOT_POUSSOIR_FROM_PORTE);

		// Wait for Notif Poussoir
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_PORTE_FROM_POUSSOIR, pdTRUE, portMAX_DELAY);

		// Enable Clamp
		command.msk    = Clamp_MSK;
		command.values = Clamp_ON;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for Clamped
		sub_msg.sensor_msk = Clamped_MSK;
		sub_msg.sensor_state = Clamped_ON;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);

		// Wait for Notif Ascenseur
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_PORTE_FROM_ASCENSEUR, pdTRUE, portMAX_DELAY);

		// Enable Porte
		command.msk    = Porte_MSK;
		command.values = Porte_ON;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for Limite Porte OFF
		sub_msg.sensor_msk = Limite_Porte_MSK;
		sub_msg.sensor_state = Limite_Porte_OFF;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, 500); // small timeout if we miss the event
		// Wait for Limite Porte ON
		sub_msg.sensor_msk = Limite_Porte_MSK;
		sub_msg.sensor_state = Limite_Porte_ON;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);

		// Notify Ascenseur
		xTaskNotifyGiveIndexed(vTask_Ascenseur_handle, NOTIF_SLOT_ASCENSEUR_FROM_PORTE);

		// Wait for Notif Ascenseur (to avoid crushing boxes)
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_PORTE_FROM_ASCENSEUR, pdTRUE, portMAX_DELAY);
	}
}

/*
 *	vTask_Ascenseur
 */
void vTask_Ascenseur (void *pvParameters)
{
	com_message_t command;
	command.tag = TAG_ACTUATORS;
	subscribe_message_t sub_msg;
	sub_msg.vTask_handle = vTask_Ascenseur_handle;

	while(1)
	{
		// Wait for Notif Chargement Palettes
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_ASCENSEUR_FROM_CHARGEMENT_PALETTES, pdTRUE, portMAX_DELAY);

		// Enable Monter Ascenseur & Disable Descendre Ascenseur & Enable Ascenseur To Limit
		command.msk    = Monter_Ascenseur_MSK | Descendre_Ascenseur_MSK | Ascenseur_To_Limit_MSK;
		command.values = Monter_Ascenseur_ON  | Descendre_Ascenseur_OFF | Ascenseur_To_Limit_ON;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for Ascenseur Etage 1 ON
		sub_msg.sensor_msk = Ascenseur_Etage_1_MSK;
		sub_msg.sensor_state = Ascenseur_Etage_1_ON;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);

		// Disable Ascenseur To Limit & Disable Monter Ascenseur
		command.msk    = Ascenseur_To_Limit_MSK | Monter_Ascenseur_MSK;
		command.values = Ascenseur_To_Limit_OFF | Monter_Ascenseur_OFF;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Notify Porte
		xTaskNotifyGiveIndexed(vTask_Porte_handle, NOTIF_SLOT_PORTE_FROM_ASCENSEUR);

		// Wait for Notif Porte
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_ASCENSEUR_FROM_PORTE, pdTRUE, portMAX_DELAY);

		// Enable Descendre Ascenseur
		command.msk    = Descendre_Ascenseur_MSK;
		command.values = Descendre_Ascenseur_ON;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for Ascenseur Etage 1 OFF & Ascenseur Etage 2 ON
		sub_msg.sensor_msk   = Ascenseur_Etage_1_MSK | Ascenseur_Etage_2_MSK;
		sub_msg.sensor_state = Ascenseur_Etage_1_OFF | Ascenseur_Etage_2_ON;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);

		// Add a small delay to be sure the boxes won't get crushed
		vTaskDelay(1000/portTICK_RATE_MS);

		// Notify Porte (to avoid crushing boxes)
		xTaskNotifyGiveIndexed(vTask_Porte_handle, NOTIF_SLOT_PORTE_FROM_ASCENSEUR);

		// Enable Ascenseur To Limit & Disable Descendre Ascenseur
		command.msk    = Ascenseur_To_Limit_MSK | Descendre_Ascenseur_MSK;
		command.values = Ascenseur_To_Limit_ON  | Descendre_Ascenseur_OFF;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Notify Porte
		xTaskNotifyGiveIndexed(vTask_Porte_handle, NOTIF_SLOT_PORTE_FROM_ASCENSEUR);

		// Wait for Notif Porte
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_ASCENSEUR_FROM_PORTE, pdTRUE, portMAX_DELAY);

		// Enable Descendre Ascenseur
		command.msk    = Descendre_Ascenseur_MSK;
		command.values = Descendre_Ascenseur_ON;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for Ascenseur Etage RDC ON
		sub_msg.sensor_msk = Ascenseur_Etage_RDC_MSK;
		sub_msg.sensor_state = Ascenseur_Etage_RDC_ON;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);

		// Notify Porte (to avoid crushing boxes)
		xTaskNotifyGiveIndexed(vTask_Porte_handle, NOTIF_SLOT_PORTE_FROM_ASCENSEUR);

		// Notify Chargement Palettes
		xTaskNotifyGiveIndexed(vTask_Chargement_Palettes_handle, NOTIF_SLOT_CHARGEMENT_PALETTES_FROM_ASCENSEUR);
	}
}

/*
 *	vTask_Chargement_Palettes
 */
void vTask_Chargement_Palettes (void *pvParameters)
{
	com_message_t command;
	command.tag = TAG_ACTUATORS;
	subscribe_message_t sub_msg;
	sub_msg.vTask_handle = vTask_Chargement_Palettes_handle;

	while(1)
	{
		// Disable Charger Palette
		command.msk    = Charger_Palette_MSK;
		command.values = Charger_Palette_OFF;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for Entree Palette ON
		sub_msg.sensor_msk = Entree_Palette_MSK;
		sub_msg.sensor_state = Entree_Palette_ON;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);

		// Enable Charger Palette
		command.msk    = Charger_Palette_MSK;
		command.values = Charger_Palette_ON;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for Entree Palette OFF
		sub_msg.sensor_msk = Entree_Palette_MSK;
		sub_msg.sensor_state = Entree_Palette_OFF;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);

		// Disable Charger Palette
		command.msk    = Charger_Palette_MSK;
		command.values = Charger_Palette_OFF;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Notify Ascenseur
		xTaskNotifyGiveIndexed(vTask_Ascenseur_handle, NOTIF_SLOT_ASCENSEUR_FROM_CHARGEMENT_PALETTES);

		// Wait for Notif Ascenseur
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_CHARGEMENT_PALETTES_FROM_ASCENSEUR, pdTRUE, portMAX_DELAY);

		// Enable Charger Palette
		command.msk    = Charger_Palette_MSK;
		command.values = Charger_Palette_ON;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for Sortie Palette OFF
		sub_msg.sensor_msk = Sortie_Palette_MSK;
		sub_msg.sensor_state = Sortie_Palette_OFF;
		xQueueSendToBack(xSubscribeQueue, &sub_msg, 0);
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_FROM_READ, pdTRUE, portMAX_DELAY);

		// Notify Distribution Palettes
		xTaskNotifyGiveIndexed(vTask_Distribution_Palettes_handle, NOTIF_SLOT_DISTRIBUTION_PALETTES_FROM_CHARGEMENT_PALETTES);
	}
}

/*
 *	vTask_Distribution_Palettes
 */
void vTask_Distribution_Palettes (void *pvParameters)
{
	com_message_t command;
	command.tag = TAG_ACTUATORS;

	// Enable all conveyers
	command.msk    = Tapis_Distribution_Palette_MSK | Tapis_Palette_vers_Ascenseur_MSK | Tapis_Fin_MSK | Remover_MSK;
	command.values = Tapis_Distribution_Palette_ON  | Tapis_Palette_vers_Ascenseur_ON  | Tapis_Fin_ON  | Remover_ON;
	xQueueSendToBack(xCommandQueue, &command, 0);

	while(1)
	{
		// Enable Distribution Palette
		command.msk    = Distribution_Palette_MSK;
		command.values = Distribution_Palette_ON;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Give it time to spawn
		vTaskDelay(1000/portTICK_RATE_MS);

		// Disable Distribution Palette
		command.msk    = Distribution_Palette_MSK;
		command.values = Distribution_Palette_OFF;
		xQueueSendToBack(xCommandQueue, &command, 0);

		// Wait for Notif Chargement Palettes
		ulTaskNotifyTakeIndexed(NOTIF_SLOT_DISTRIBUTION_PALETTES_FROM_CHARGEMENT_PALETTES, pdTRUE, portMAX_DELAY);
	}
}

void vApplicationIdleHook(void)
{
    // Entre en sleep
    __WFE();  // Wait For Event
}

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

