/*
 * delay.h
 *
 *  Created on: Feb 26, 2025
 *      Author: lucas
 */

#ifndef BSP_INC_DELAY_H_
#define BSP_INC_DELAY_H_

#include "stm32f0xx.h"

/*
 * Software counting delays
 */

void BSP_DELAY_ms	(uint32_t delay);
void BSP_DELAY_us	(uint32_t delay);

#endif /* BSP_INC_DELAY_H_ */
