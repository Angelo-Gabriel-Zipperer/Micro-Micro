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

void Engine_Init(void);
void Engine_Update(float dt);   // Updates player movement & firing
void Engine_Render(void);       // Renders 3D walls, crosshair, and weapon to OLED

#endif /* SRC_ENGINE_H_ */
