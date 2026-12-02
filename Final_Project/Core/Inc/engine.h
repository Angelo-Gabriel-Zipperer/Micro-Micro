/*
 * engine.h
 *
 *  Created on: Dec 1, 2026
 *      Author: Angelo Gabriel Zipperer
 */

#ifndef ENGINE_H
#define ENGINE_H

#include <stdint.h>

#define MAP_WIDTH   16
#define MAP_HEIGHT  16
#define SCREEN_W    128
#define SCREEN_H    64
#define MAX_ENEMIES 5

void Engine_Init(void);
void Engine_Update(float dt);   // Updates player movement & firing
void Engine_Render(void);       // Renders 3D walls, crosshair, and weapon to OLED
void Engine_UpdateMatrixMap(void);	//Link the 8x8 Matrix with the map

typedef enum {
    HUD_MODE_LIFE = 0,
    HUD_MODE_AMMO
} HudMode_t;

HudMode_t Engine_GetHudMode(void);
int Engine_GetLife(void);
int Engine_GetAmmo(void);

#endif /* SRC_ENGINE_H_ */
