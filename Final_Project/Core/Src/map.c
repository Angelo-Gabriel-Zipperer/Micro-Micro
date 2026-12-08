/*
 * map.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Angelo Gabriel Zipperer
 */

#include "map.h"
#include "main.h"

static volatile uint8_t matrix_fb[8] = {0};
static volatile uint8_t matrix_ready = 0;

static void Matrix_AllOff(void) {
    GPIOC->BSRR = (0x0F00U << 16);   // PC8..PC11 LOW (7-seg digits OFF)
    GPIOC->BSRR = 0x00FFU;           // PC0..PC7 HIGH (Matrix PNP rows OFF)
    GPIOB->BSRR = (0xFF00U << 16);   // PB8..PB15 LOW (Matrix NPN columns OFF)
}

void MatrixMap_DrawRow(uint8_t row) {
    if (!matrix_ready || row > 7U) return;

    Matrix_AllOff();
    GPIOB->BSRR = ((uint32_t)matrix_fb[row]) << 8;
    GPIOC->BSRR = (1U << (row + 16U));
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

void MatrixMap_UpdateFromPlayer(const uint8_t map[16][16], float posX, float posY,
                                const float *enemyX, const float *enemyY,
                                const uint8_t *enemyAlive, int enemyCount) {
    int px = (int)posX;
    int py = (int)posY;
    uint32_t now = HAL_GetTick();
    uint8_t player_blink = ((now / 120U) % 2U);
    uint8_t enemy_blink  = ((now / 60U) % 2U);

    for (int r = 0; r < 8; r++) {
        uint8_t row_bits = 0;
        int map_y = py - 4 + r;

        for (int c = 0; c < 8; c++) {
            int map_x = px - 4 + c;

            if (r == 4 && c == 4) {
                if (player_blink) row_bits |= (1U << c);
            } else if (map_x < 0 || map_x >= 16 || map_y < 0 || map_y >= 16) {
                row_bits |= (1U << c);
            } else if (map[map_y][map_x] > 0) {
                row_bits |= (1U << c);
            }
        }
        matrix_fb[r] = row_bits;
    }

    // Overlay alive enemies onto the 8x8 radar window
    if (enemy_blink && enemyX && enemyY && enemyAlive) {
        for (int i = 0; i < enemyCount; i++) {
            if (!enemyAlive[i]) continue;
            int ex = (int)enemyX[i] - (px - 4);
            int ey = (int)enemyY[i] - (py - 4);
            if (ex >= 0 && ex < 8 && ey >= 0 && ey < 8 && !(ex == 4 && ey == 4)) {
                matrix_fb[ey] |= (1U << ex);
            }
        }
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

void MatrixMap_ShowBossHP(int hp) {
    int cols = (hp > 0) ? ((hp + 9) / 10) : 0; // 80 -> 8 cols, 70 -> 7 ... 0 -> 0
    for (int row = 0; row < 8; row++) {
        uint8_t row_bits = 0;
        for (int col = 0; col < cols; col++) {
            row_bits |= (1U << col); // Swap to (7 - col) if bar drains left-to-right
        }
        matrix_fb[row] = row_bits;   // Replace 'matrix_fb' with your matrix buffer name in map.c
    }
}
