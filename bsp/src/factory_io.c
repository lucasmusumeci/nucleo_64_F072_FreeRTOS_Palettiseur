/*
 * factory_io.c
 *
 *  Created on: 5 d�c. 2020
 *      Author: Laurent
 */

#include "stm32f0xx.h"
#include "factory_io.h"


extern uint8_t	tx_dma_buffer[SIZE_TX_BUFFER];

void FACTORY_IO_Prepare_CommandQueue_Msg(uint32_t msk, uint32_t values, com_message_t msg)
{
	// Prepare frame buffer
	msg[0] = TAG_ACTUATORS; 							// Actuators tag

	msg[1] = (uint8_t) (msk & 0x000000FF);			// msk byte #1
	msg[2] = (uint8_t)((msk & 0x0000FF00) >>8U );	// msk byte #2
	msg[3] = (uint8_t)((msk & 0x00FF0000) >>16U);	// msk byte #3
	msg[4] = (uint8_t)((msk & 0xFF000000) >>24U);	// msk byte #4

	msg[5] = (uint8_t) (values & 0x000000FF);			// values byte #1
	msg[6] = (uint8_t)((values & 0x0000FF00) >>8U );	// values byte #2
	msg[7] = (uint8_t)((values & 0x00FF0000) >>16U);	// values byte #3
	msg[8] = (uint8_t)((values & 0xFF000000) >>24U);	// values byte #4
}

/*
 * FACTORY_IO_Actuators_Set
 * Prepare le buffer TX_DMA en fonction de la commande recue et de l'etat des capteurs
 */
void FACTORY_IO_Actuators_Set(out_message_t msg, uint32_t *sensors_state)
{
	tx_dma_buffer[0] = TAG_ACTUATORS;
	tx_dma_buffer[1] = ( ~msg[1] & (*sensors_state & 0x000000FF)) 	    | (msg[1] & msg[5]);
	tx_dma_buffer[2] = ((~msg[2] & (*sensors_state & 0x0000FF00)) >>8U)  | (msg[2] & msg[6]);
	tx_dma_buffer[3] = ((~msg[3] & (*sensors_state & 0x00FF0000)) >>16U) | (msg[3] & msg[7]);
	tx_dma_buffer[4] = ((~msg[4] & (*sensors_state & 0xFF000000)) >>24U) | (msg[4] & msg[8]);
	tx_dma_buffer[5] = 0x00;
	tx_dma_buffer[6] = '\n';

	// Reconstruct sensor states into uint32_t to update sensor state variable
	*sensors_state = tx_dma_buffer[1] | (tx_dma_buffer[2] <<8U) | (tx_dma_buffer[3] <<16U) | (tx_dma_buffer[4] <<24U);
}

/*
 * FACTORY_IO_Sensors_Get
 */
extern uint8_t	rx_dma_buffer[FRAME_LENGTH];

uint8_t	FACTORY_IO_Single_Sensor_Get(uint32_t msk)
{
	uint32_t	sstates;

	// Build 32-bit sensors states representation
	sstates = 0x00000000;

	sstates |= rx_dma_buffer[1];
	sstates |= (rx_dma_buffer[2] <<8U );
	sstates |= (rx_dma_buffer[3] <<16U);
	sstates |= (rx_dma_buffer[4] <<24U);

	// Perform logical comparison with mask
	if ((sstates & msk) == 0)
	{
		return 0;
	}

	else
	{
		return 1;
	}
}

uint32_t FACTORY_IO_Sensor_Get(uint32_t msk)
{
	uint32_t	sstates;

	// Build 32-bit sensors states representation
	sstates = 0x00000000;

	sstates |= rx_dma_buffer[1];
	sstates |= (rx_dma_buffer[2] <<8U );
	sstates |= (rx_dma_buffer[3] <<16U);
	sstates |= (rx_dma_buffer[4] <<24U);

	return sstates;
}

uint8_t FACTORY_IO_Sensors_State_Received()
{
	if(rx_dma_buffer[0] == TAG_SENSORS) return 1;
	return 0;
}
/*
 * Force Factory IO to send sensors and actuators states
 */
/*
void FACTORY_IO_update(void)
{
	uint8_t	buffer[2];
	uint8_t	n;

	// Prepare frame buffer
	buffer[0] = TAG_UPDATE; 		// Update tag
	buffer[1] = '\n';

	// Send buffer over UART
	for(n=0; n<2; n++)
	{
		while ( (USART2->ISR & USART_ISR_TC) != USART_ISR_TC);
		USART2->TDR = buffer[n];
	}
}
*/





