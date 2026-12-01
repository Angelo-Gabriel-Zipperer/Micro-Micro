/*
 * oled.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Angelo Gabriel Zipperer
 */
#include "oled.h"
#include <string.h>

// Change this if you end up routing I2C to hi2c2 or hi2c3 in CubeMX
extern I2C_HandleTypeDef hi2c2;

uint8_t oled_buffer[1024];

void OLED_Init(void) {
    HAL_Delay(100); // Wait for OLED power to stabilize

    uint8_t init_cmds[] = {
        0xAE,       // Display OFF
        0xD5, 0x80, // Set display clock divide ratio
        0xA8, 0x3F, // Set multiplex ratio (64)
        0xD3, 0x00, // Set display offset to 0
        0x40,       // Set start line to 0
        0x8D, 0x14, // Enable internal charge pump
        0x20, 0x00, // Horizontal addressing mode
        0xA1,       // Segment re-map (column 127 = SEG0)
        0xC8,       // COM output scan direction (remapped)
        0xDA, 0x12, // COM pins hardware configuration (128x64)
        0x81, 0xCF, // Set contrast
        0xD9, 0xF1, // Set pre-charge period
        0xDB, 0x40, // Set VCOMH deselect level
        0xA4,       // Output follows RAM content
        0xA6,       // Normal display (not inverted)
        0x21, 0, 127, // Column address 0..127
        0x22, 0, 7,   // Page address 0..7
        0xAF        // Display ON
    };

    for (uint32_t i = 0; i < sizeof(init_cmds); i++) {
        HAL_I2C_Mem_Write(&hi2c2, OLED_I2C_ADDR, 0x00, 1, &init_cmds[i], 1, 100);
    }

    OLED_Clear();
    OLED_Update();
}

void OLED_Update(void) {
    // Blast the entire 1024-byte buffer to the screen in one go
    // Control byte 0x40 tells the OLED to treat the payload as pixel data
    HAL_I2C_Mem_Write(&hi2c2, OLED_I2C_ADDR, 0x40, 1, oled_buffer, 1024, 100);
}

void OLED_Clear(void) {
    memset(oled_buffer, 0, sizeof(oled_buffer));
}

void OLED_DrawPixel(int x, int y, int color) {
    if (x < 0 || x >= 128 || y < 0 || y >= 64) return;
    
    // The screen is divided into 8 horizontal bands (pages) of 8 pixels high
    int page = y / 8;
    int bit_pos = y % 8;
    
    if (color) {
        oled_buffer[x + (page * 128)] |= (1 << bit_pos);  // Set bit
    } else {
        oled_buffer[x + (page * 128)] &= ~(1 << bit_pos); // Clear bit
    }
}

// The heart of the raycaster: drawing vertical slices of walls
void OLED_DrawVertLine(int x, int y_start, int y_end, int color) {
    if (x < 0 || x >= 128) return;
    
    // Clamp Y values to screen bounds
    if (y_start < 0) y_start = 0;
    if (y_end > 63) y_end = 63;
    if (y_start > y_end) return;

    for (int y = y_start; y <= y_end; y++) {
        OLED_DrawPixel(x, y, color);
    }
}

void OLED_DrawBitmap(const uint8_t *bitmap) {
    memcpy(oled_buffer, bitmap, 1024);
    HAL_I2C_Mem_Write(&hi2c2, OLED_I2C_ADDR, 0x40, 1, oled_buffer, 1024, 100);
}
