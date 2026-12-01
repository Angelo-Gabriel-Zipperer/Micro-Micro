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
void MatrixMap_UpdateFromPlayer(const uint8_t map[16][16], float posX, float posY);
void MatrixMap_Refresh(void); // Call rapidly in main loop (or timer IT)

#endif /* INC_MAP_H_ */
