/*
 * map.h
 *
 *  Created on: Dec 1, 2026
 *      Author: Aluno
 */

#ifndef MATRIX_MAP_H
#define MATRIX_MAP_H

#include <stdint.h>

void MatrixMap_Init(void);
void MatrixMap_UpdateFromPlayer(const uint8_t map[16][16], float posX, float posY,
        						const float *enemyX, const float *enemyY,
								const uint8_t *enemyAlive, int enemyCount);
void MatrixMap_DrawRow(uint8_t row); // Called every 1 ms from SysTick_Handler
void MatrixMap_ShowBossHP(int hp);

#endif /* INC_MAP_H_ */
