/*
 * map.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Aluno
 */

#include "map.h"
#include "main.h"

// Each byte holds 8 column bits for one row (bit 0 = CL0/PB8 ... bit 7 = CL7/PB15)
static uint8_t matrix_fb[8] = {0};

static void Matrix_AllOff(void) {
    // Rows HIGH = PNP transistors OFF; Columns LOW = NPN transistors OFF
    GPIOC->BSRR = 0x00FF;            // Set PC0..PC7 HIGH (OFF)
    GPIOB->BSRR = (0xFF00U << 16);   // Reset PB8..PB15 LOW (OFF)
}

void MatrixMap_Init(void) {
    Matrix_AllOff();
}

// Builds an 8x8 local radar window centered on the player
void MatrixMap_UpdateFromPlayer(const uint8_t map[16][16], float posX, float posY) {
    int px = (int)posX;
    int py = (int)posY;
    uint32_t now = HAL_GetTick();
    uint8_t player_blink = ((now / 200) % 2); // Blink player LED every 200 ms

    for (int r = 0; r < 8; r++) {
        uint8_t row_bits = 0;
        int map_y = py - 4 + r;

        for (int c = 0; c < 8; c++) {
            int map_x = px - 4 + c;

            if (r == 4 && c == 4) {
                // Player position at center (4,4)
                if (player_blink) row_bits |= (1U << c);
            } else if (map_x < 0 || map_x >= 16 || map_y < 0 || map_y >= 16) {
                row_bits |= (1U << c); // Treat out-of-bounds as solid wall
            } else if (map[map_y][map_x] > 0) {
                row_bits |= (1U << c); // Wall cell ON
            }
        }
        matrix_fb[r] = row_bits;
    }
}

// Multiplexes all 8 rows (call once per frame or in a 1 ms timer interrupt)
void MatrixMap_Refresh(void) {
    for (int r = 0; r < 8; r++) {
        Matrix_AllOff();

        // Load column bits onto PB8..PB15
        uint32_t cols = ((uint32_t)matrix_fb[r]) << 8;
        GPIOB->BSRR = cols;

        // Pull row r (PC0..PC7) LOW to turn on PNP driver
        GPIOC->BSRR = (1U << (r + 16));

        // Short hold (~150 us) for uniform brightness
        for (volatile int d = 0; d < 1200; d++) { __NOP(); }
    }
    Matrix_AllOff();
}
