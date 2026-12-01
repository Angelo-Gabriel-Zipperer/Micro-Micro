/*
 * map.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Aluno
 */

#include "map.h"
#include "main.h"

static volatile uint8_t matrix_fb[8] = {0};
static volatile uint8_t matrix_ready = 0;

static void Matrix_AllOff(void) {
    GPIOC->BSRR = 0x00FFU;           // PC0..PC7 HIGH (PNP rows OFF)
    GPIOB->BSRR = (0xFF00U << 16);   // PB8..PB15 LOW (NPN columns OFF)
}

void MatrixMap_Init(void) {
    // Ensure PC4 (Row 4, where the player sits) is configured as output
    __HAL_RCC_GPIOC_CLK_ENABLE();
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    Matrix_AllOff();
    matrix_ready = 1;
}

void MatrixMap_UpdateFromPlayer(const uint8_t map[16][16], float posX, float posY) {
    int px = (int)posX;
    int py = (int)posY;
    uint8_t player_blink = ((HAL_GetTick() / 120U) % 2U); // Fast 120 ms blink

    for (int r = 0; r < 8; r++) {
        uint8_t row_bits = 0;
        int map_y = py - 4 + r;

        for (int c = 0; c < 8; c++) {
            int map_x = px - 4 + c;

            if (r == 4 && c == 4) {
                if (player_blink) row_bits |= (1U << c); // Blinking player at center
            } else if (map_x < 0 || map_x >= 16 || map_y < 0 || map_y >= 16) {
                row_bits |= (1U << c); // Outer boundary wall
            } else if (map[map_y][map_x] > 0) {
                row_bits |= (1U << c); // Solid wall LED ON
            }
        }
        matrix_fb[r] = row_bits;
    }
}

// Advances 1 row every 1 ms (full 8x8 frame every 8 ms = 125 Hz)
void MatrixMap_Tick_1ms(void) {
    if (!matrix_ready) return;

    static uint8_t current_row = 0;
    Matrix_AllOff();

    // Set column bits on PB8..PB15
    GPIOB->BSRR = ((uint32_t)matrix_fb[current_row]) << 8;

    // Pull active row (PC0..PC7) LOW
    GPIOC->BSRR = (1U << (current_row + 16));

    current_row = (current_row + 1) & 0x07U;
}
