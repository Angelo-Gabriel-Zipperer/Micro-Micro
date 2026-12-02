/*
 * 7seg.h
 *
 *  Created on: Dec 1, 2026
 *      Author: Angelo Gabriel Zipperer
 */

#ifndef SEG7_H
#define SEG7_H

#include <stdint.h>

void Seg7_Init(void);	//Iniciate the displays
void Seg7_Clear(void);	//Clear the displays on start
void Seg7_SetDisplay(char prefix, int value); // e.g. ('L', 100) -> "L100", ('A', 50) -> "A 50"
void Seg7_DrawDigit(uint8_t digit);           // Called by SysTick for digits 0..3

#endif /* INC_7SEG_H_ */
