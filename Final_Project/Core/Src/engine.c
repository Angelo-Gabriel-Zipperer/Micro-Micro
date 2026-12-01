/*
 * engine.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Angelo Gabriel Zipperer
 */

#include "engine.h"
#include "oled.h"
#include "controls.h"
#include <math.h>

// 1 = Solid Wall, 0 = Empty Floor
static const uint8_t world_map[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,1,0,0,1,1,1,0,0,0,1},
    {1,0,0,1,0,0,0,0,0,1,0,0,0,0,0,1},
    {1,0,0,1,0,0,1,0,0,1,0,0,1,0,0,1},
    {1,0,0,0,0,0,1,0,0,0,0,0,1,0,0,1},
    {1,1,1,0,1,1,1,0,0,0,0,0,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,1},
    {1,0,1,1,0,0,0,0,0,1,0,0,0,0,0,1},
    {1,0,1,0,0,0,1,1,0,1,1,1,1,0,0,1},
    {1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,0,0,1,0,0,0,1,0,0,0,0,1},
    {1,0,0,1,0,0,0,0,0,0,1,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// Player position, direction vector, and camera plane (FOV ~66 deg)
static float posX, posY;
static float dirX, dirY;
static float planeX, planeY;

// Weapon recoil / muzzle flash timer (in seconds)
static float shoot_timer = 0.0f;

void Engine_Init(void) {
    posX = 2.5f;
    posY = 2.5f;
    dirX = 1.0f;
    dirY = 0.0f;
    planeX = 0.0f;
    planeY = 0.66f;
    shoot_timer = 0.0f;
}

void Engine_Update(float dt) {
    float move_input = Controls_GetMove(); // -1.0f to +1.0f
    float turn_input = Controls_GetTurn(); // -1.0f to +1.0f

    const float move_speed = 3.2f * dt;    // Grid units per second
    const float rot_speed  = 2.2f * dt;    // Radians per second
    const float margin     = 0.25f;        // Collision radius from walls

    // 1. Forward / Backward movement with wall sliding
    if (move_input != 0.0f) {
        float stepX = dirX * move_input * move_speed;
        float stepY = dirY * move_input * move_speed;

        float nextX = posX + stepX;
        float checkX = nextX + (stepX > 0 ? margin : -margin);
        if (world_map[(int)posY][(int)checkX] == 0) {
            posX = nextX;
        }

        float nextY = posY + stepY;
        float checkY = nextY + (stepY > 0 ? margin : -margin);
        if (world_map[(int)checkY][(int)posX] == 0) {
            posY = nextY;
        }
    }

    // 2. Rotate camera direction and camera plane
    if (turn_input != 0.0f) {
        float angle = turn_input * rot_speed; // Flip sign if left/right feels inverted
        float cosA = cosf(angle);
        float sinA = sinf(angle);

        float oldDirX = dirX;
        dirX = dirX * cosA - dirY * sinA;
        dirY = oldDirX * sinA + dirY * cosA;

        float oldPlaneX = planeX;
        planeX = planeX * cosA - planeY * sinA;
        planeY = oldPlaneX * sinA + planeY * cosA;
    }

    // 3. Handle weapon trigger (P4 / BTN_WEAPON or BTN_SHOOT)
    if (Controls_ReadButton(BTN_WEAPON) || Controls_ReadButton(BTN_SHOOT)) {
        shoot_timer = 0.12f; // 120 ms recoil & muzzle flash
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
    }

    if (shoot_timer > 0.0f) {
        shoot_timer -= dt;
        if (shoot_timer <= 0.0f) {
            shoot_timer = 0.0f;
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
        }
    }
}

static void Draw_HUD_And_Weapon(void) {
    // Center crosshair
    OLED_DrawPixel(64, 32, 1);
    OLED_DrawPixel(61, 32, 1);
    OLED_DrawPixel(67, 32, 1);
    OLED_DrawPixel(64, 29, 1);
    OLED_DrawPixel(64, 35, 1);

    // Simple DOOM-style centered pistol barrel at bottom of screen
    int recoil = (shoot_timer > 0.0f) ? 3 : 0;
    int top_y = 48 + recoil;

    for (int x = 58; x <= 70; x++) {
        OLED_DrawVertLine(x, top_y, 63, 0); // Clear background behind gun
    }
    OLED_DrawVertLine(58, top_y, 63, 1);     // Left barrel edge
    OLED_DrawVertLine(70, top_y, 63, 1);     // Right barrel edge
    for (int x = 58; x <= 70; x++) {
        OLED_DrawPixel(x, top_y, 1);         // Top sight bar
    }
    OLED_DrawVertLine(64, top_y - 2, top_y, 1); // Front sight post

    // Muzzle flash burst when firing
    if (shoot_timer > 0.04f) {
        OLED_DrawVertLine(64, 38, 45, 1);
        OLED_DrawVertLine(61, 41, 45, 1);
        OLED_DrawVertLine(67, 41, 45, 1);
    }
}

void Engine_Render(void) {
    OLED_Clear();

    for (int x = 0; x < SCREEN_W; x++) {
        // Camera X coordinate in range [-1, +1]
        float cameraX = 2.0f * (float)x / (float)SCREEN_W - 1.0f;
        float rayDirX = dirX + planeX * cameraX;
        float rayDirY = dirY + planeY * cameraX;

        int mapX = (int)posX;
        int mapY = (int)posY;

        float deltaDistX = (rayDirX == 0.0f) ? 1e30f : fabsf(1.0f / rayDirX);
        float deltaDistY = (rayDirY == 0.0f) ? 1e30f : fabsf(1.0f / rayDirY);

        float sideDistX, sideDistY;
        int stepX, stepY;

        if (rayDirX < 0) {
            stepX = -1;
            sideDistX = (posX - (float)mapX) * deltaDistX;
        } else {
            stepX = 1;
            sideDistX = ((float)mapX + 1.0f - posX) * deltaDistX;
        }

        if (rayDirY < 0) {
            stepY = -1;
            sideDistY = (posY - (float)mapY) * deltaDistY;
        } else {
            stepY = 1;
            sideDistY = ((float)mapY + 1.0f - posY) * deltaDistY;
        }

        // Digital Differential Analysis (DDA) loop
        int hit = 0;
        int side = 0;
        while (hit == 0) {
            if (sideDistX < sideDistY) {
                sideDistX += deltaDistX;
                mapX += stepX;
                side = 0;
            } else {
                sideDistY += deltaDistY;
                mapY += stepY;
                side = 1;
            }
            if (mapX < 0 || mapX >= MAP_WIDTH || mapY < 0 || mapY >= MAP_HEIGHT) {
                hit = 1;
            } else if (world_map[mapY][mapX] > 0) {
                hit = 1;
            }
        }

        float perpWallDist = (side == 0) ? (sideDistX - deltaDistX) : (sideDistY - deltaDistY);
        if (perpWallDist < 0.05f) perpWallDist = 0.05f;

        int lineHeight = (int)((float)SCREEN_H / perpWallDist);
        int drawStart = -lineHeight / 2 + SCREEN_H / 2;
        int drawEnd   =  lineHeight / 2 + SCREEN_H / 2;

        // Draw walls with 1-bit monochrome depth shading:
        // North/South walls (side == 0) render solid; East/West walls (side == 1) render striped
        if (side == 0 || (x % 2 == 0)) {
            OLED_DrawVertLine(x, drawStart, drawEnd, 1);
        } else {
            // Always draw top and bottom wall edges so corners stay sharp
            OLED_DrawPixel(x, drawStart, 1);
            OLED_DrawPixel(x, drawEnd, 1);
        }
    }

    Draw_HUD_And_Weapon();
    OLED_Update();
}
