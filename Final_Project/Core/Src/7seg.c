/*
 * 7seg.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Angelo Gabriel Zipperer
 */

#include "7seg.h"
#include "main.h"

// Bit order: bit0=A(PC0), bit1=B(PC1), ..., bit6=G(PC6), bit7=DP(PC7)
static const uint8_t digit_lut[10] = {
    0x3F, // 0
    0x06, // 1
    0x5B, // 2
    0x4F, // 3
    0x66, // 4
    0x6D, // 5
    0x7D, // 6
    0x07, // 7
    0x7F, // 8
    0x6F  // 9
};

#define SEG_BLANK  0x00
#define SEG_CHAR_L 0x38 // D, E, F
#define SEG_CHAR_A 0x77 // A, B, C, E, F, G

static volatile uint8_t seg_fb[4] = {0, 0, 0, 0};
static volatile uint8_t seg_ready = 0;

void Seg7_Init(void) {
    // Turn off all 4 digit selects (PC8..PC11)
#if SEG7_INVERT_DIGITS
    GPIOC->BSRR = 0x0F00U;
#else
    GPIOC->BSRR = (0x0F00U << 16);
#endif
    seg_ready = 1;
}

void Seg7_SetDisplay(char prefix, int value) {
    if (value < 0) value = 0;
    if (value > 999) value = 999;

    uint8_t d0 = SEG_BLANK;
    if (prefix == 'L') d0 = SEG_CHAR_L;
    else if (prefix == 'A') d0 = SEG_CHAR_A;

    int hundreds = (value / 100) % 10;
    int tens     = (value / 10) % 10;
    int ones     = value % 10;

    seg_fb[0] = d0;
    seg_fb[1] = (value >= 100) ? digit_lut[hundreds] : SEG_BLANK;
    seg_fb[2] = (value >= 10)  ? digit_lut[tens]     : SEG_BLANK;
    seg_fb[3] = digit_lut[ones];
}

void Seg7_DrawDigit(uint8_t digit) {
    if (!seg_ready || digit > 3U) return;

    // 1. Blank 8x8 matrix columns (PB8..PB15 LOW) and all 7-seg digits
    GPIOB->BSRR = (0xFF00U << 16);
#if SEG7_INVERT_DIGITS
    GPIOC->BSRR = 0x0F00U;
#else
    GPIOC->BSRR = (0x0F00U << 16);
#endif

    // 2. Output segment pattern onto PC0..PC7
    uint8_t pat = seg_fb[digit];
#if SEG7_INVERT_SEGMENTS
    pat = ~pat;
#endif
    GPIOC->BSRR = ((uint32_t)((~pat) & 0xFFU) << 16) | (uint32_t)(pat & 0xFFU);

    // 3. Enable the selected digit (PC8..PC11)
    uint32_t dig_bit = (1U << (8U + digit));
#if SEG7_INVERT_DIGITS
    GPIOC->BSRR = (dig_bit << 16);
#else
    GPIOC->BSRR = dig_bit;
#endif
}
