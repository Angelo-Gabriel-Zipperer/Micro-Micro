/*
 * 7seg.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Angelo Gabriel Zipperer
 */

#include "7seg.h"
#include "main.h"

// Bit order: bit0=A(PB8) ... bit6=G(PB14), bit7=DP(PB15)
static const uint8_t digit_lut[10] = {
    0b00111111, // 0
    0b00000110, // 1
    0b01011011, // 2
    0b01001111, // 3
    0b01100110, // 4
    0b01101101, // 5
    0b01111101, // 6
    0b00000111, // 7
    0b01111111, // 8
    0b01101111  // 9
};

#define SEG_BLANK  0x00U
#define SEG_CHAR_X 0b01110110U // B, C, E, F, G

// Stored in physical pin order: [0]=PC8 (units), [1]=PC9 (leftmost), [2]=PC10 (hundreds), [3]=PC11 (tens)
static volatile uint8_t seg_pins_fb[4] = {0, 0, 0, 0};
static volatile uint8_t seg_ready = 0;

void Seg7_Clear(void) {
    seg_pins_fb[0] = SEG_BLANK;
    seg_pins_fb[1] = SEG_BLANK;
    seg_pins_fb[2] = SEG_BLANK;
    seg_pins_fb[3] = SEG_BLANK;
}

void Seg7_Init(void) {
    GPIOC->BSRR = (0x0F00U << 16); // PC8..PC11 LOW (digits OFF)
    GPIOB->BSRR = (0xFF00U << 16); // PB8..PB15 LOW (segments OFF)
    Seg7_Clear();
    seg_ready = 1;
}

void Seg7_SetDisplay(char prefix, int value) {
    if (value < 0) value = 0;
    if (value > 999) value = 999;

    int hundreds = (value / 100) % 10;
    int tens     = (value / 10) % 10;
    int ones     = value % 10;

    if (prefix == 'X') {
        // Format: "X050" (zero-padded 3-digit ammo)
        seg_pins_fb[1] = SEG_CHAR_X;           // PC9: 'X'
        seg_pins_fb[2] = digit_lut[hundreds];  // PC10: hundreds (always shown)
        seg_pins_fb[3] = digit_lut[tens];      // PC11: tens (always shown)
        seg_pins_fb[0] = digit_lut[ones];      // PC8: ones
    } else {
        // Format: " 100" / "  90" (plain numbers for life)
        seg_pins_fb[1] = SEG_BLANK;
        seg_pins_fb[2] = (value >= 100) ? digit_lut[hundreds] : SEG_BLANK;
        seg_pins_fb[3] = (value >= 10)  ? digit_lut[tens]     : SEG_BLANK;
        seg_pins_fb[0] = digit_lut[ones];
    }
}

void Seg7_DrawDigit(uint8_t digit) {
    if (!seg_ready || digit > 3U) return;

    // 1. Blank all 7-seg digits (PC8..PC11 LOW), turn off 8x8 matrix rows (PC0..PC7 HIGH), and clear PB8..PB15
    GPIOC->BSRR = (0x0F00U << 16) | 0x00FFU;
    GPIOB->BSRR = (0xFF00U << 16);

    // 2. Output segment pattern onto PB8..PB15
    GPIOB->BSRR = ((uint32_t)seg_pins_fb[digit]) << 8;

    // 3. Enable the active digit select pin (PC8..PC11 HIGH)
    GPIOC->BSRR = (1U << (8U + digit));
}
