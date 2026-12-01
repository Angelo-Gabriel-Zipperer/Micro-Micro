/*
 * 7seg.h
 *
 *  Created on: Dec 1, 2026
 *      Author: Angelo Gabriel Zipperer
 */

#ifndef SEG7_H
#define SEG7_H

#include <stdint.h>

// Set to 1 if segments look inverted (common-anode) or digits are active-low
#define SEG7_INVERT_SEGMENTS  0
#define SEG7_INVERT_DIGITS    0

void Seg7_Init(void);
void Seg7_SetDisplay(char prefix, int value); // e.g. ('L', 100) -> "L100", ('A', 50) -> "A 50"
void Seg7_DrawDigit(uint8_t digit);           // Called by SysTick for digits 0..3

#endif /* INC_7SEG_H_ */
