/*
 * engine.c
 *
 *  Created on: Dec 1, 2026
 *      Author: Angelo Gabriel Zipperer
 */

#include "engine.h"
#include "oled.h"
#include "controls.h"
#include "map.h"
#include "main.h"
#include <math.h>

static const uint8_t world_map[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,1,0,0,0,1,0,0,0,0,0,0,1},
    {1,0,0,0,1,0,0,0,1,0,1,0,0,0,0,1},
    {1,1,1,1,1,0,1,1,1,0,1,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,0,0,1,0,0,0,0,1},
    {1,0,0,0,1,0,0,0,0,0,1,1,0,0,1,1},
    {1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,1},
    {1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,1},
    {1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};


#define NUM_MONSTER_TYPES 3 // [type][0 = Living, 1 = Dead][16 rows]
// 16x16 DOOM-style horned imp sprite (each uint16_t is one row, MSB = left pixel)
static const uint16_t enemy_sprites[NUM_MONSTER_TYPES][2][16] = {
    // Monster Type 0 - Resistor
    {
    	// [0] Living
    	{
    	    0x0000, // Row 0
    	    0x0000, // Row 1
    	    0x0000, // Row 2
    	    0x0000, // Row 3
    	    0x0000, // Row 4
    	    0x1188, // Row 5  (top of zig-zag)
    	    0x6A56, // Row 6  (middle of zig-zag)
    	    0x4422, // Row 7  (bottom of zig-zag + leads)
    	    0x4002, // Row 8  (left & right legs)
    	    0x4002, // Row 9
    	    0x4002, // Row 10
    	    0x4002, // Row 11
    	    0x4002, // Row 12
    	    0x4002, // Row 13
    	    0x0000, // Row 14
    	    0x0000  // Row 15
    	},
        // [1] Dead frame
        {
            0x0000,	//0
			0x0000,	//1
			0x0000,	//2
			0x0000,	//3
			0x0000,	//4
			0x1FF8,	//5
			0x7FFE,	//6
			0x5FFA,	//7
			0x4002,	//8
			0x4002,	//9
			0x4002,	//10
			0x4002,	//11
			0x4002,	//12
			0x4002,	//13
			0x0000,	//14
			0x0000  //15
        }
    },
	// Monster Type 1 - Capacitor
	    {
	        // [0] Living frame
	        {
	            0x0000,	//0
				0x0000,	//1
	            0x0000,	//2
				0x0380,	//3
				0x0440,	//4
				0x05C0,	//5
				0x05C0,	//6
				0x05C0,	//7
				0x05C0,	//8
				0x0380,	//9
				0x0280,	//10
				0x0280,	//11
				0x0280,	//12
				0x0080,	//13
				0x0000,	//14
				0x0000	//15
	        },
	        // [1] Dead frame
	        {
		            0x0000,	//0
					0x0000,	//1
		            0x0280, //2
					0x0820, //3
					0x0440,	//4
					0x29E8,	//5
					0x0BE0,	//6
					0x0BE0,	//7
					0x25D0,	//8
					0x0380,	//9
					0x0280, //10
					0x0280,	//11
					0x0280,	//12
					0x0080,	//13
					0x0000,	//14
					0x0000	//15
	        }
	    },
		// Monster Type 2 - Inductor
		    {
		        // [0] Living frame
		        {
			        0x0000,	//0
					0x0000,	//1
			        0x0000,	//2
					0x0000,	//3
					0x0000,	//4
					0x0DB0,	//5
					0x724E,	//6
					0x524A,	//7
					0x4002,	//8
					0x4002,	//9
					0x4002,	//10
					0x4002,	//11
					0x4002,	//12
					0x4002,	//13
					0x0000,	//14
					0x0000	//15
		        },
		        // [1] Dead frame
		        {
			            0x0000,	//0
						0x0000,	//1
			            0x0000,	//2
						0x0000,	//3
						0x0000,	//4
						0x0D30,	//5
						0x724E,	//6
						0x524A,	//7
						0x4082,	//8
						0x4002,	//9
						0x4002,	//10
						0x4002,	//11
						0x4002,	//12
						0x4002,	//13
						0x0000,	//14
						0x0000	//15
		        }
		    }
};

typedef struct {
      float x;
      float y;
      int hp;
      uint8_t alive;
      uint8_t type;
      float hit_timer;
      float attack_cd;
} Enemy_t;
static Enemy_t enemies[MAX_ENEMIES];
static float z_buffer[SCREEN_W];

static float posX, posY;
static float dirX, dirY;
static float planeX, planeY;

static float shoot_timer = 0.0f;
static float damage_flash = 0.0f;
static uint8_t current_weapon = 0; // 0 = Pistol, 1 = Shotgun
static int player_life = 100;
static int player_ammo = 50;
static HudMode_t hud_mode = HUD_MODE_AMMO;
static uint8_t game_state = 0; // 0 = Playing, 1 = Victory, 2 = Game Over

static void Spawn_Enemies(void) {
    const float coords[MAX_ENEMIES][2] = {
        { 4.5f,  2.5f},
        { 8.5f,  4.5f},
        {11.5f,  7.5f},
        { 4.5f,  9.5f},
        {13.5f, 13.5f}
    };
    // 0 = Resistor, 1 = Capacitor, 2 = Inductor
    const uint8_t types[MAX_ENEMIES] = { 0, 1, 2, 1, 2 };
    const int     hps[MAX_ENEMIES]   = { 2, 2, 3, 2, 4 }; // Inductor takes more hits

    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].x = coords[i][0];
        enemies[i].y = coords[i][1];
        enemies[i].type = types[i];
        enemies[i].hp = hps[i];
        enemies[i].alive = 1;
        enemies[i].hit_timer = 0.0f;
        enemies[i].attack_cd = 1.0f;
    }
}

void Engine_Init(void) {
    posX = 8.5f;    // Middle X (column 8)
    posY = 14.5f;   // Lowest open Y (row 14, just above the row-15 border wall)
    dirX = 0.0f;    // Facing North (up the map)
    dirY = -1.0f;
    planeX = 0.66f; // Camera plane perpendicular to North
    planeY = 0.0f;

    shoot_timer = 0.0f;
    damage_flash = 0.0f;
    current_weapon = 0;
    player_life = 100;
    player_ammo = 50;
    hud_mode = HUD_MODE_AMMO;
    game_state = 0;

    Spawn_Enemies();
}

// Checks straight-line wall occlusion between (x0, y0) and (x1, y1)
static uint8_t Has_LineOfSight(float x0, float y0, float x1, float y1) {
    float dx = x1 - x0;
    float dy = y1 - y0;
    float dist = sqrtf(dx * dx + dy * dy);
    int steps = (int)(dist * 4.0f);
    if (steps < 1) return 1;

    float sx = dx / (float)steps;
    float sy = dy / (float)steps;
    float cx = x0;
    float cy = y0;

    for (int i = 0; i < steps; i++) {
        cx += sx;
        cy += sy;
        int mx = (int)cx;
        int my = (int)cy;
        if (mx < 0 || mx >= MAP_WIDTH || my < 0 || my >= MAP_HEIGHT) return 0;
        if (world_map[my][mx] > 0) return 0;
    }
    return 1;
}

static void Handle_Player_Shot(void) {
    int damage = (current_weapon == 0) ? 1 : 2;
    float max_angle = (current_weapon == 0) ? 0.14f : 0.28f; // Shotgun has wider spread
    float max_range = (current_weapon == 0) ? 10.0f : 6.0f;

    int best_idx = -1;
    float best_dist = max_range;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].alive) continue;

        float dx = enemies[i].x - posX;
        float dy = enemies[i].y - posY;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist > best_dist || dist < 0.1f) continue;

        // Forward dot product and perpendicular offset
        float forward = (dx * dirX + dy * dirY) / dist;
        float side_off = fabsf(dx * (-dirY) + dy * dirX) / dist;

        if (forward > 0.7f && side_off <= max_angle && Has_LineOfSight(posX, posY, enemies[i].x, enemies[i].y)) {
            best_dist = dist;
            best_idx = i;
        }
    }

    if (best_idx >= 0) {
        enemies[best_idx].hp -= damage;
        enemies[best_idx].hit_timer = 0.18f;
        if (enemies[best_idx].hp <= 0) {
            enemies[best_idx].alive = 0;
        }
    }
}

static void Update_Enemies(float dt) {
    int alive_count = 0;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].alive) continue;
        alive_count++;

        if (enemies[i].hit_timer > 0.0f) {
            enemies[i].hit_timer -= dt;
            if (enemies[i].hit_timer < 0.0f) enemies[i].hit_timer = 0.0f;
        }
        if (enemies[i].attack_cd > 0.0f) {
            enemies[i].attack_cd -= dt;
        }

        float dx = posX - enemies[i].x;
        float dy = posY - enemies[i].y;
        float dist = sqrtf(dx * dx + dy * dy);

        // Chase player when within 6.5 units and visible
        if (dist < 6.5f && dist > 1.1f && Has_LineOfSight(enemies[i].x, enemies[i].y, posX, posY)) {
            float speed = 1.1f * dt;
            float vx = (dx / dist) * speed;
            float vy = (dy / dist) * speed;

            if (world_map[(int)enemies[i].y][(int)(enemies[i].x + vx * 2.0f)] == 0) {
                enemies[i].x += vx;
            }
            if (world_map[(int)(enemies[i].y + vy * 2.0f)][(int)enemies[i].x] == 0) {
                enemies[i].y += vy;
            }
        }

        // Melee / close attack when within 1.6 units
        if (dist <= 1.6f && enemies[i].attack_cd <= 0.0f) {
            player_life -= 10;
            if (player_life < 0) player_life = 0;
            enemies[i].attack_cd = 1.4f;
            damage_flash = 0.15f;
            hud_mode = HUD_MODE_LIFE; // Briefly switch 7-seg to show Life drop
        }
    }

    if (alive_count == 0) {
        game_state = 1; // Victory!
    } else if (player_life <= 0) {
        game_state = 2; // Game Over!
    }
}

void Engine_Update(float dt) {
    // If Victory or Game Over, pressing P1 restarts the match
    if (game_state != 0) {
        if (Controls_ReadButton(BTN_FIRE)) {
            Controls_ClearAll();
            Engine_Init();
        }
        return;
    }

    float move_input = Controls_GetMove();
    float turn_input = Controls_GetTurn();

    const float move_speed = 3.2f * dt;
    const float rot_speed  = 2.2f * dt;
    const float margin     = 0.25f;

    // 1. Movement with wall sliding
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

    // 2. Camera rotation
    if (turn_input != 0.0f) {
        float angle = turn_input * rot_speed;
        float cosA = cosf(angle);
        float sinA = sinf(angle);

        float oldDirX = dirX;
        dirX = dirX * cosA - dirY * sinA;
        dirY = oldDirX * sinA + dirY * cosA;

        float oldPlaneX = planeX;
        planeX = planeX * cosA - planeY * sinA;
        planeY = oldPlaneX * sinA + planeY * cosA;
    }

    // 3. P1: Fire weapon
    if (Controls_ReadButton(BTN_FIRE) && player_ammo > 0) {
        shoot_timer = (current_weapon == 0) ? 0.12f : 0.22f;
        player_ammo--;
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
        Handle_Player_Shot();
    }

    // 4. P2: Change weapon
    if (Controls_ReadButton(BTN_WEAPON)) {
        current_weapon = !current_weapon;
    }

    // 5. P3: Show Life on 7-seg
    if (Controls_ReadButton(BTN_SHOW_LIFE)) {
        hud_mode = HUD_MODE_LIFE;
    }

    // 6. P4: Show Ammo on 7-seg
    if (Controls_ReadButton(BTN_SHOW_AMMO)) {
        hud_mode = HUD_MODE_AMMO;
    }

    if (shoot_timer > 0.0f) {
        shoot_timer -= dt;
        if (shoot_timer <= 0.0f) {
            shoot_timer = 0.0f;
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
        }
    }

    if (damage_flash > 0.0f) {
        damage_flash -= dt;
        if (damage_flash < 0.0f) damage_flash = 0.0f;
    }

    Update_Enemies(dt);
}

static void Render_Enemies(void) {
    // Sort enemy indices back-to-front (painter's algorithm)
    int order[MAX_ENEMIES];
    float dist_sq[MAX_ENEMIES];
    for (int i = 0; i < MAX_ENEMIES; i++) {
        order[i] = i;
        float dx = enemies[i].x - posX;
        float dy = enemies[i].y - posY;
        dist_sq[i] = dx * dx + dy * dy;
    }
    for (int i = 0; i < MAX_ENEMIES - 1; i++) {
        for (int j = i + 1; j < MAX_ENEMIES; j++) {
            if (dist_sq[order[i]] < dist_sq[order[j]]) {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }

    float invDet = 1.0f / (planeX * dirY - dirX * planeY);

    for (int idx = 0; idx < MAX_ENEMIES; idx++) {
        int i = order[idx];

        // 0 = Living sprite, 1 = Dead corpse sprite
        uint8_t anim_frame = enemies[i].alive ? 0 : 1;
        uint8_t is_flashing = (enemies[i].alive && enemies[i].hit_timer > 0.0f);

        float spriteX = enemies[i].x - posX;
        float spriteY = enemies[i].y - posY;

        float transformX = invDet * (dirY * spriteX - dirX * spriteY);
        float transformY = invDet * (-planeY * spriteX + planeX * spriteY);

        if (transformY <= 0.2f) continue; // Behind camera

        int spriteScreenX = (int)((SCREEN_W / 2.0f) * (1.0f + transformX / transformY));
        int spriteSize = (int)fabsf((float)SCREEN_H / transformY);
        if (spriteSize > 96) spriteSize = 96;
        if (spriteSize < 2) continue;

        int drawStartY = -spriteSize / 2 + SCREEN_H / 2;
        int drawEndY   =  spriteSize / 2 + SCREEN_H / 2;
        int drawStartX = -spriteSize / 2 + spriteScreenX;
        int drawEndX   =  spriteSize / 2 + spriteScreenX;

        for (int stripe = drawStartX; stripe < drawEndX; stripe++) {
            if (stripe < 0 || stripe >= SCREEN_W) continue;
            if (transformY >= z_buffer[stripe]) continue; // Occluded by closer wall

            int texX = ((stripe - drawStartX) * 16) / spriteSize;
            if (texX < 0) texX = 0;
            if (texX > 15) texX = 15;

            int draw_texX = texX;
            if (enemies[i].alive && ((HAL_GetTick() / 250U) % 2U)) {
                draw_texX = 15 - texX; // Mirrors living sprite left-to-right for walk animation
            }
            uint16_t col_mask = (1U << (15 - draw_texX));

            int y0 = (drawStartY < 0) ? 0 : drawStartY;
            int y1 = (drawEndY >= SCREEN_H) ? (SCREEN_H - 1) : drawEndY;
            const uint16_t *spr = enemy_sprites[enemies[i].type][anim_frame];

                        for (int y = y0; y <= y1; y++) {
                            int texY = ((y - drawStartY) * 16) / spriteSize;
                            if (texY < 0) texY = 0;
                            if (texY > 15) texY = 15;

                            uint8_t pixel_on = (spr[texY] & col_mask) ? 1 : 0;

                            if (pixel_on) {
                                // Draw enemy body in BLACK (0), or flash stripes when hit
                                uint8_t color = is_flashing ? ((y + stripe) & 1U) : 0U;
                                OLED_DrawPixel(stripe, y, color);
                            } else {
                                // 1-pixel WHITE outline around the black sprite so it stands out on black floor/ceiling
                                uint8_t left_on  = (draw_texX > 0)  && (spr[texY] & (1U << (16 - draw_texX)));
                                uint8_t right_on = (draw_texX < 15) && (spr[texY] & (1U << (14 - draw_texX)));
                                uint8_t up_on    = (texY > 0)       && (spr[texY - 1] & col_mask);
                                uint8_t down_on  = (texY < 15)      && (spr[texY + 1] & col_mask);

                                if (left_on || right_on || up_on || down_on) {
                                    OLED_DrawPixel(stripe, y, 1U);
                                }
                            }

            }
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

    // Damage border flash when hit by an enemy
    if (damage_flash > 0.0f) {
        OLED_DrawVertLine(0, 0, 63, 1);
        OLED_DrawVertLine(127, 0, 63, 1);
    }

    // Weapon sprite (Pistol vs Double-Barrel Shotgun)
    int recoil = (shoot_timer > 0.0f) ? 3 : 0;
    int top_y = (current_weapon == 0 ? 48 : 45) + recoil;
    int half_w = (current_weapon == 0) ? 6 : 11;

    for (int x = 64 - half_w; x <= 64 + half_w; x++) {
        OLED_DrawVertLine(x, top_y, 63, 0);
    }
    OLED_DrawVertLine(64 - half_w, top_y, 63, 1);
    OLED_DrawVertLine(64 + half_w, top_y, 63, 1);
    if (current_weapon == 1) {
        OLED_DrawVertLine(64, top_y, 63, 1);
    }
    for (int x = 64 - half_w; x <= 64 + half_w; x++) {
        OLED_DrawPixel(x, top_y, 1);
    }
    OLED_DrawVertLine(64, top_y - 2, top_y, 1);

    if (shoot_timer > 0.04f) {
        OLED_DrawVertLine(64, 38, 45, 1);
        OLED_DrawVertLine(61, 41, 45, 1);
        OLED_DrawVertLine(67, 41, 45, 1);
    }
}

static void Draw_End_Banner(uint8_t won) {
    OLED_Clear();
    // Draw a crisp double border frame
    for (int x = 10; x < 118; x++) {
        OLED_DrawPixel(x, 12, 1);
        OLED_DrawPixel(x, 51, 1);
    }
    OLED_DrawVertLine(10, 12, 51, 1);
    OLED_DrawVertLine(117, 12, 51, 1);

    if (won) {
        // Big "WIN" in center (x = 42..86, y = 22..42)
        // W
        OLED_DrawVertLine(42, 22, 42, 1);
        OLED_DrawVertLine(48, 30, 42, 1);
        OLED_DrawVertLine(54, 22, 42, 1);
        for (int x = 42; x <= 54; x++) OLED_DrawPixel(x, 42, 1);
        // I
        OLED_DrawVertLine(64, 22, 42, 1);
        // N
        OLED_DrawVertLine(74, 22, 42, 1);
        OLED_DrawVertLine(86, 22, 42, 1);
        for (int i = 0; i <= 12; i++) OLED_DrawPixel(74 + i, 22 + (i * 20) / 12, 1);
    } else {
        // Big "DEAD" in center (x = 34..94, y = 22..42)
        // D
        OLED_DrawVertLine(34, 22, 42, 1);
        OLED_DrawVertLine(44, 24, 40, 1);
        for (int x = 34; x <= 43; x++) { OLED_DrawPixel(x, 22, 1); OLED_DrawPixel(x, 42, 1); }
        // E
        OLED_DrawVertLine(50, 22, 42, 1);
        for (int x = 50; x <= 60; x++) { OLED_DrawPixel(x, 22, 1); OLED_DrawPixel(x, 32, 1); OLED_DrawPixel(x, 42, 1); }
        // A
        OLED_DrawVertLine(66, 24, 42, 1);
        OLED_DrawVertLine(76, 24, 42, 1);
        for (int x = 67; x <= 75; x++) { OLED_DrawPixel(x, 22, 1); OLED_DrawPixel(x, 32, 1); }
        // D
        OLED_DrawVertLine(82, 22, 42, 1);
        OLED_DrawVertLine(92, 24, 40, 1);
        for (int x = 82; x <= 91; x++) { OLED_DrawPixel(x, 22, 1); OLED_DrawPixel(x, 42, 1); }
    }
    OLED_Update();
}

void Engine_Render(void) {
    if (game_state == 1) { Draw_End_Banner(1); return; }
    if (game_state == 2) { Draw_End_Banner(0); return; }

    OLED_Clear();

    // 1. Cast walls and store perpendicular distance in z_buffer[]
    for (int x = 0; x < SCREEN_W; x++) {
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
        z_buffer[x] = perpWallDist;

        int lineHeight = (int)((float)SCREEN_H / perpWallDist);
        int drawStart = -lineHeight / 2 + SCREEN_H / 2;
        int drawEnd   =  lineHeight / 2 + SCREEN_H / 2;

        if (side == 0 || (x % 2 == 0)) {
            OLED_DrawVertLine(x, drawStart, drawEnd, 1);
        } else {
            OLED_DrawPixel(x, drawStart, 1);
            OLED_DrawPixel(x, drawEnd, 1);
        }
    }

    // 2. Render billboard enemies clipped by z_buffer[]
    Render_Enemies();

    // 3. Draw crosshair and weapon overlay
    Draw_HUD_And_Weapon();

    OLED_Update();
}

void Engine_UpdateMatrixMap(void) {
    float ex[MAX_ENEMIES];
    float ey[MAX_ENEMIES];
    uint8_t alive[MAX_ENEMIES];

    for (int i = 0; i < MAX_ENEMIES; i++) {
        ex[i] = enemies[i].x;
        ey[i] = enemies[i].y;
        alive[i] = enemies[i].alive;
    }

    MatrixMap_UpdateFromPlayer(world_map, posX, posY, ex, ey, alive, MAX_ENEMIES);
}

HudMode_t Engine_GetHudMode(void) { return hud_mode; }
int Engine_GetLife(void)          { return player_life; }
int Engine_GetAmmo(void)          { return player_ammo; }
