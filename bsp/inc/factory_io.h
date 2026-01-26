/*
 * factory_io.h
 *
 *  Created on: 5 d�c. 2020
 *      Author: Laurent
 */
#include "main.h"
#include "stm32f0xx_it.h"

#ifndef BSP_INC_FACTORY_IO_H_
#define BSP_INC_FACTORY_IO_H_


#define	FRAME_LENGTH		14
#define FRAME_LENGTH_ACT	7
#define FRAME_LENGTH_SENS	7

#define	TAG_SENSORS			0xA8
#define	TAG_ACTUATORS		0xAD
#define TAG_UPDATE			0xA3

#define SIZE_TX_BUFFER	 	50
#define SIZE_COM_MESSAGE	9
#define SIZE_UPDATE_MESSAGE	2

// Structures and typedefs
typedef uint8_t out_message_t[SIZE_TX_BUFFER];

// [0xAD(1byte)][Msk(4bytes)][Values(4bytes)]
typedef uint8_t com_message_t[SIZE_COM_MESSAGE];

// [0xA3]['\n']
typedef uint8_t update_message_t[SIZE_UPDATE_MESSAGE];

/*
 * Actuators defines
 */

#define Distribution_Cartons_ON 1<<(0+0)
#define Distribution_Cartons_OFF 0<<(0+0)
#define Distribution_Cartons_MSK 1<<(0+0)

#define Tapis_Distribution_Cartons_ON 1<<(1+0)
#define Tapis_Distribution_Cartons_OFF 0<<(1+0)
#define Tapis_Distribution_Cartons_MSK 1<<(1+0)

#define Blocage_Entree_Palettiseur_ON 1<<(2+0)
#define Blocage_Entree_Palettiseur_OFF 0<<(2+0)
#define Blocage_Entree_Palettiseur_MSK 1<<(2+0)

#define Porte_ON 1<<(3+0)
#define Porte_OFF 0<<(3+0)
#define Porte_MSK 1<<(3+0)

#define Poussoir_ON 1<<(4+0)
#define Poussoir_OFF 0<<(4+0)
#define Poussoir_MSK 1<<(4+0)

#define Clamp_ON 1<<(5+0)
#define Clamp_OFF 0<<(5+0)
#define Clamp_MSK 1<<(5+0)

#define Monter_Ascenseur_ON 1<<(6+0)
#define Monter_Ascenseur_OFF 0<<(6+0)
#define Monter_Ascenseur_MSK 1<<(6+0)

#define Descendre_Ascenseur_ON 1<<(7+1)
#define Descendre_Ascenseur_OFF 0<<(7+1)
#define Descendre_Ascenseur_MSK 1<<(7+1)

#define Ascenseur_To_Limit_ON 1<<(8+1)
#define Ascenseur_To_Limit_OFF 0<<(8+1)
#define Ascenseur_To_Limit_MSK 1<<(8+1)

#define Distribution_Palette_ON 1<<(9+1)
#define Distribution_Palette_OFF 0<<(9+1)
#define Distribution_Palette_MSK 1<<(9+1)

#define Charger_Palette_ON 1<<(10+1)
#define Charger_Palette_OFF 0<<(10+1)
#define Charger_Palette_MSK 1<<(10+1)

#define Tapis_Carton_vers_Palettiseur_ON 1<<(11+1)
#define Tapis_Carton_vers_Palettiseur_OFF 0<<(11+1)
#define Tapis_Carton_vers_Palettiseur_MSK 1<<(11+1)

#define Tourner_Carton_ON 1<<(12+1)
#define Tourner_Carton_OFF 0<<(12+1)
#define Tourner_Carton_MSK 1<<(12+1)

#define Decharger_Palettiseur_ON 1<<(13+1)
#define Decharger_Palettiseur_OFF 0<<(13+1)
#define Decharger_Palettiseur_MSK 1<<(13+1)

#define Charger_Palettiseur_ON 1<<(14+2)
#define Charger_Palettiseur_OFF 0<<(14+2)
#define Charger_Palettiseur_MSK 1<<(14+2)

#define Decharger_Palette_ON 1<<(15+2)
#define Decharger_Palette_OFF 0<<(15+2)
#define Decharger_Palette_MSK 1<<(15+2)

#define Tapis_Palette_vers_Ascenseur_ON 1<<(16+2)
#define Tapis_Palette_vers_Ascenseur_OFF 0<<(16+2)
#define Tapis_Palette_vers_Ascenseur_MSK 1<<(16+2)

#define Tapis_Distribution_Palette_ON 1<<(17+2)
#define Tapis_Distribution_Palette_OFF 0<<(17+2)
#define Tapis_Distribution_Palette_MSK 1<<(17+2)

#define Tapis_Fin_ON 1<<(18+2)
#define Tapis_Fin_OFF 0<<(18+2)
#define Tapis_Fin_MSK 1<<(18+2)

#define Remover_ON 1<<(19+2)
#define Remover_OFF 0<<(19+2)
#define Remover_MSK 1<<(19+2)

/*
 * Sensors defines
 */

#define Carton_Distribue_ON 1<<(0+0)
#define Carton_Distribue_OFF 0<<(0+0)
#define Carton_Distribue_MSK 1<<(0+0)

#define Carton_Envoye_ON 1<<(1+0)
#define Carton_Envoye_OFF 0<<(1+0)
#define Carton_Envoye_MSK 1<<(1+0)

#define Entree_Palettiseur_ON 1<<(2+0)
#define Entree_Palettiseur_OFF 0<<(2+0)
#define Entree_Palettiseur_MSK 1<<(2+0)

#define Porte_Ouverte_ON 1<<(3+0)
#define Porte_Ouverte_OFF 0<<(3+0)
#define Porte_Ouverte_MSK 1<<(3+0)

#define Limite_Poussoir_ON 1<<(4+0)
#define Limite_Poussoir_OFF 0<<(4+0)
#define Limite_Poussoir_MSK 1<<(4+0)

#define Clamped_ON 1<<(5+0)
#define Clamped_OFF 0<<(5+0)
#define Clamped_MSK 1<<(5+0)

#define Ascenseur_Etage_RDC_ON 1<<(6+0)
#define Ascenseur_Etage_RDC_OFF 0<<(6+0)
#define Ascenseur_Etage_RDC_MSK 1<<(6+0)

#define Ascenseur_Etage_1_ON 1<<(7+1)
#define Ascenseur_Etage_1_OFF 0<<(7+1)
#define Ascenseur_Etage_1_MSK 1<<(7+1)

#define Ascenseur_Etage_2_ON 1<<(8+1)
#define Ascenseur_Etage_2_OFF 0<<(8+1)
#define Ascenseur_Etage_2_MSK 1<<(8+1)

#define Sortie_Palette_ON 1<<(9+1)
#define Sortie_Palette_OFF 0<<(9+1)
#define Sortie_Palette_MSK 1<<(9+1)

#define Limite_Porte_ON 1<<(10+1)
#define Limite_Porte_OFF 0<<(10+1)
#define Limite_Porte_MSK 1<<(10+1)

#define Ascenseur_en_Mouvement_ON 1<<(11+1)
#define Ascenseur_en_Mouvement_OFF 0<<(11+1)
#define Ascenseur_en_Mouvement_MSK 1<<(11+1)

#define Entree_Palette_ON 1<<(12+1)
#define Entree_Palette_OFF 0<<(12+1)
#define Entree_Palette_MSK 1<<(12+1)

/*
 * Receiving buffer from Factory I/O Python bridge
 *
 * Works with DMA in circular mode, therefore nothing special has to be done
 * to retrieve latest states. One should simply read the content of rx_dma_buffer[]
 *
 * 7 bytes for sensors
 * [0]  -> 0xA8	Sensors tag
 * [1]  -> 7-bit data byte #1 [  0 ->  6 ]
 * [2]  -> 7-bit data byte #2 [  7 -> 13 ]
 * [3]  -> 7-bit data byte #3 [ 14 -> 20 ]
 * [4]  -> 7-bit data byte #4 [ 21 -> 27 ]
 * [5]  -> CRC
 * [6]  -> '\n'
 *
 * 7 bytes for Actuators
 * [7]  -> 0xAD	Actuators tag
 * [8]  -> 7-bit data byte #1 [  0 ->  6 ]
 * [9]  -> 7-bit data byte #2 [  7 -> 13 ]
 * [10] -> 7-bit data byte #3 [ 14 -> 20 ]
 * [11] -> 7-bit data byte #4 [ 21 -> 27 ]
 * [12] -> CRC
 * [13] -> '\n'
 *
 */

/*
 * Public functions
 */


/*
 * FACTORY_IO_Actuators_Set
 *
 * Sets Factory IO scene all actuators based on a 32-bit states parameter
 *
 *            -------------------------------------------------------------------------------------------------
 * cmd bit    |31|30|29|28|27|26|25|24|23|22|21|20|19|18|17|16|15|14|13|12|11|10| 9| 8| 7| 6| 5| 4| 3| 2| 1| 0|
 *            -------------------------------------------------------------------------------------------------
 * Actuator @ |##|27|26|25|24|23|22|21|##|20|19|18|17|16|15|14|##|13|12|11|10| 9| 8| 7|##| 6| 5| 4| 3| 2| 1| 0|
 *            -------------------------------------------------------------------------------------------------
 *
 * Note : only 7-bit representation is used to allow special tags to be specified when MSB is set
 *
 */

/*
 * Prepare le message à envoyer dans la queue en fonction du masque et des valeurs d'actionneurs souhaitees
 */
void FACTORY_IO_Prepare_CommandQueue_Msg(uint32_t msk, uint32_t values, com_message_t msg);

/*
 * Prepare le buffer TX_DMA en fonction de la commande recue et de l'etat des capteurs
 */
void FACTORY_IO_Actuators_Set(out_message_t msg, uint32_t *sensors_state);

/*
 * FACTORY_IO_Sensors_Get
 *
 * Get Factory IO scene single-sensor state based on a 32-bit mask
 *
 *           -------------------------------------------------------------------------------------------------
 * bit       |31|30|29|28|27|26|25|24|23|22|21|20|19|18|17|16|15|14|13|12|11|10| 9| 8| 7| 6| 5| 4| 3| 2| 1| 0|
 *           -------------------------------------------------------------------------------------------------
 * Sensor @  |##|27|26|25|24|23|22|21|##|20|19|18|17|16|15|14|##|13|12|11|10| 9| 8| 7|##| 6| 5| 4| 3| 2| 1| 0|
 *           -------------------------------------------------------------------------------------------------
 *
 * Note : only 7-bit representation is used to allow special tags to be specified when MSB is set
 *
 */
uint8_t	FACTORY_IO_Single_Sensor_Get(uint32_t msk);

uint32_t	FACTORY_IO_Sensor_Get(uint32_t msk);

uint8_t FACTORY_IO_Sensors_State_Received(void);


/*
 * Force Factory IO scene to send sensors and actuators states
 *
 * These are automatically received in the rx_dma_buffer[] array
 */
//void FACTORY_IO_update (void);


#endif /* BSP_INC_FACTORY_IO_H_ */
