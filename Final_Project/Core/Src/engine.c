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
#include <string.h>

#define BOSS_DOOR_X 5
#define BOSS_DOOR_Y 3
// Wall Bricks
static const uint16_t wall_brick[16] = {
    0x0000, // Mortar
    0x7F7F, // Brick row A
    0x7F7F,
    0x7F7F,
    0x0000, // Mortar
    0xF7F7, // Brick row B (staggered)
    0xF7F7,
    0xF7F7,
    0x0000, // Mortar
    0x7F7F, // Brick row A
    0x7F7F,
    0x7F7F,
    0x0000, // Mortar
    0xF7F7, // Brick row B (staggered)
    0xF7F7,
    0xF7F7
};
//World Map
// Mutable active map used by raycaster, collision, and radar
static uint8_t world_map[MAP_HEIGHT][MAP_WIDTH];

// Level 1 template: tile '2' at [3][5] is the locked boss door
static const uint8_t level1_map[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,0,0,0,1,0,0,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,1,0,1,0,0,0,0,1},
    {1,1,1,1,1,2,1,1,1,0,1,0,0,0,0,1}, // <-- '2' = locked Boss Door (x=5, y=3)
    {1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,0,0,1,1,0,0,1,1},
    {1,1,1,1,1,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// 9x9 Boss Arena (7x7 walkable interior inside the 16x16 array)
static const uint8_t boss_arena_map[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

static uint8_t door_open = 0;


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

#define NUM_WEAPONS 3 // 0 = Taser, 1 = Pistol, 2 = Shotgun

// [weapon][0 = Idle, 1 = Fire Frame 1, 2 = Fire Frame 2][16 rows]
static const uint16_t weapon_sprites[NUM_WEAPONS][3][16] = {
    // 0: Taser
    {
        { // taser0 (Idle)
            0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
            0x0000, 0x0000, 0x0480, 0x0B40, 0x0840, 0x0780, 0x0480, 0x0780
        },
        { // taser1 (Spark 1)
            0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0840,
            0x0480, 0x0B40, 0x14A0, 0x0B40, 0x0840, 0x0780, 0x0480, 0x0780
        },
        { // taser2 (Spark 2)
            0x0000, 0x0000, 0x0000, 0x0480, 0x0300, 0x0780, 0x0300, 0x0480,
            0x0000, 0x0B40, 0x14A0, 0x0B40, 0x0840, 0x0780, 0x0480, 0x0780
        }
    },
    // 1: Stylish Pistol
    {
        { // gun0 (Idle)
            0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
            0x0000, 0x0000, 0x0380, 0x0640, 0x0740, 0x0740, 0x0740, 0x0740
        },
        { // gun1 (Muzzle flash)
            0x0000, 0x0000, 0x0000, 0x0000, 0x0380, 0x07C0, 0x06C0, 0x07C0,
            0x0380, 0x0000, 0x0380, 0x0640, 0x0740, 0x0740, 0x0740, 0x0740
        },
        { // gun2 (Smoke / sparks)
            0x0000, 0x0000, 0x0000, 0x0000, 0x0540, 0x0280, 0x0540, 0x0280,
            0x0540, 0x0000, 0x0380, 0x0640, 0x0740, 0x0740, 0x0740, 0x0740
        }
    },
    // 2: Shotgun
    {
        { // shoot0 (Idle)
            0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
            0x0000, 0x0000, 0x0000, 0x0240, 0x05A0, 0x05A0, 0x05A0, 0x05A0
        },
        { // shoot1 (Blast 1)
            0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0240,
            0x0240, 0x0000, 0x0000, 0x0240, 0x05A0, 0x05A0, 0x05A0, 0x05A0
        },
        { // shoot2 (Blast 2)
            0x0000, 0x0000, 0x0000, 0x0810, 0x05A0, 0x0240, 0x05A0, 0x0810,
            0x0000, 0x0000, 0x0000, 0x0240, 0x05A0, 0x05A0, 0x05A0, 0x05A0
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
	        { 2.5f,  4.5f}, // <-- Moved out of the locked boss room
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
//----Boss Setup-----
typedef enum {
    STATE_EXPLORE = 0,
    STATE_BOSS_INTRO,
    STATE_BOSS_FIGHT,
    STATE_VICTORY,
    STATE_GAMEOVER
} GameState_t;

typedef struct {
    float x, y;
    int hp;              // Starts at 80
    uint8_t sprite_idx;  // 0: dael0, 1: dael1, 2: dael2, 3: dael3, 4: dael4
    float state_timer;   // Intro cutscene & attack timers
    float hit_timer;     // White/dither flash when damaged
    float attack_cd;     // Cooldown between punches
    uint8_t atk_phase;   // 0: chasing (dael2), 1: wind-up (dael3), 2: punch (dael4)
} Boss_t;

typedef struct {
    float x, y;
    uint8_t type;        // 0 = Health (+25 HP), 1 = Ammo (+6)
    uint8_t active;
    float spawn_timer;
    float respawn_delay;
} Pickup_t;

static Boss_t boss;
static Pickup_t pickups[2];

// 24x24 Boss Sprites ("Cabeca de Lampada"): dael0..dael4 (24 bits per row, MSB = left)
static const uint32_t boss_sprites[5][24] = {
    // [0] dael0 - Encounter
    {
        0x000000, 0x000000, 0x000000, 0x000000, 0x0001C0, 0x000620,
        0x000920, 0x000940, 0x000480, 0x000BC0, 0x003CC0, 0x005A80,
        0x006300, 0x007C00, 0x01CC00, 0x012000, 0x009000, 0x009800,
        0x00D800, 0x00C000, 0x000000, 0x000000, 0x000000, 0x000000
    },
    // [1] dael1 - Wake up
    {
        0x000000, 0x000000, 0x002000, 0x005000, 0x008800, 0x008800,
        0x00A800, 0x00D800, 0x008800, 0x007000, 0x002000, 0x00F800,
        0x017400, 0x022200, 0x022200, 0x062300, 0x067300, 0x008800,
        0x008800, 0x008800, 0x018C00, 0x018C00, 0x000000, 0x000000
    },
    // [2] dael2 - Normal pose
    {
        0x000000, 0x000000, 0x002000, 0x005000, 0x008800, 0x008800,
        0x00A800, 0x00D800, 0x008800, 0x0C7180, 0x1C21C0, 0x1CF9C0,
        0x097480, 0x062300, 0x002000, 0x002000, 0x007000, 0x008800,
        0x008800, 0x008800, 0x018C00, 0x018C00, 0x000000, 0x000000
    },
    // [3] dael3 - Boss punch wind-up
    {
        0x000000, 0x000000, 0x002000, 0x005000, 0x008800, 0x008800,
        0x00A800, 0x00D800, 0x008800, 0x007000, 0x002000, 0x01F800,
        0x01F400, 0x032380, 0x032380, 0x002380, 0x007000, 0x008C00,
        0x008C00, 0x008000, 0x018000, 0x018000, 0x000000, 0x000000
    },
    // [4] dael4 - Boss punch strike
    {
        0x000000, 0x000000, 0x002000, 0x005000, 0x008800, 0x008800,
        0x00A800, 0x00D800, 0x008800, 0x007000, 0x002000, 0x00FC00,
        0x017C00, 0x0E2300, 0x0E2300, 0x0E2000, 0x007000, 0x018800,
        0x018800, 0x018800, 0x000C00, 0x000C00, 0x000000, 0x000000
    }
};

// 16x16 Pickup icons: [0] = Health Cross (+), [1] = Ammo Box
static const uint16_t pickup_sprites[2][16] = {
    { 0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x03C0,0x03C0,0x0FF0,0x0FF0,0x03C0,0x03C0,0x0000,0x0000,0x0000,0x0000 },
    { 0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x05A0,0x0DB0,0x0FF0,0x0FF0,0x0FF0,0x0FF0,0x0000,0x0000,0x0000,0x0000 }
};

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
    memcpy(world_map, level1_map, sizeof(world_map));
    door_open = 0;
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
    //                                       Taser  Solda  Capacitor
    const int   dmg_table[NUM_WEAPONS]    = { 1,     2,     4    };
    const float spread_table[NUM_WEAPONS] = { 0.30f, 0.16f, 0.28f};
    const float range_table[NUM_WEAPONS]  = { 3.0f, 10.0f,  6.5f };

    int   damage    = dmg_table[current_weapon];
    float max_angle = spread_table[current_weapon];
    float max_range = range_table[current_weapon];

    // Boss Fight target check
    if (game_state == STATE_BOSS_FIGHT && boss.hp > 0) {
        float dx = boss.x - posX;
        float dy = boss.y - posY;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist <= max_range && dist > 0.1f) {
            float forward  = (dx * dirX + dy * dirY) / dist;
            float side_off = fabsf(dx * (-dirY) + dy * dirX) / dist;
            if (forward > 0.7f && side_off <= max_angle) {
                boss.hp -= damage;
                boss.hit_timer = 0.15f;
                if (boss.hp <= 0) {
                    boss.hp = 0;
                    game_state = STATE_VICTORY;
                }
            }
        }
        return;
    }

    // Normal level target check
    int best_idx = -1;
    float best_dist = max_range;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].alive) continue;
        float dx = enemies[i].x - posX;
        float dy = enemies[i].y - posY;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist > best_dist || dist < 0.1f) continue;

        float forward  = (dx * dirX + dy * dirY) / dist;
        float side_off = fabsf(dx * (-dirY) + dy * dirX) / dist;
        if (forward > 0.7f && side_off <= max_angle && Has_LineOfSight(posX, posY, enemies[i].x, enemies[i].y)) {
            best_dist = dist;
            best_idx = i;
        }
    }

    if (best_idx >= 0) {
        enemies[best_idx].hp -= damage;
        enemies[best_idx].hit_timer = 0.18f;
        if (enemies[best_idx].hp <= 0) enemies[best_idx].alive = 0;
    }
}

static void Start_Boss_Intro(void) {
    memcpy(world_map, boss_arena_map, sizeof(world_map));

    // Lock player inside 9x9 arena facing North
    posX = 4.5f;  posY = 7.5f;
    dirX = 0.0f;  dirY = -1.0f;
    planeX = 0.66f; planeY = 0.0f;

    boss.x = 4.5f;
    boss.y = 2.5f;
    boss.hp = 80;
    boss.sprite_idx = 0;   // Start at dael0 (Encounter)
    boss.state_timer = 0.0f;
    boss.hit_timer = 0.0f;
    boss.attack_cd = 1.0f;
    boss.atk_phase = 0;

    // Health kit (+25 HP) spawns 5s after fight begins
    pickups[0] = (Pickup_t){ 2.0f, 2.0f, 0, 0, 5.0f, 10.0f };
    // Ammo kit (+6) spawns 8s after fight begins
    pickups[1] = (Pickup_t){ 6.5f, 2.0f, 1, 0, 8.0f, 10.0f };

    game_state = STATE_BOSS_INTRO;
}

static void Update_Pickups(float dt) {
    for (int i = 0; i < 2; i++) {
        if (!pickups[i].active) {
            pickups[i].spawn_timer -= dt;
            if (pickups[i].spawn_timer <= 0.0f) pickups[i].active = 1;
        } else {
            float dx = posX - pickups[i].x;
            float dy = posY - pickups[i].y;
            if (dx * dx + dy * dy < 0.55f) {
                if (pickups[i].type == 0) {
                    player_life += 25;
                    if (player_life > 100) player_life = 100;
                    hud_mode = HUD_MODE_LIFE;
                } else {
                    player_ammo += 6;
                    hud_mode = HUD_MODE_AMMO;
                }
                pickups[i].active = 0;
                pickups[i].spawn_timer = pickups[i].respawn_delay;
            }
        }
    }
}

static void Update_Boss(float dt) {
    if (boss.hit_timer > 0.0f) {
        boss.hit_timer -= dt;
        if (boss.hit_timer < 0.0f) boss.hit_timer = 0.0f;
    }

    float dx = posX - boss.x;
    float dy = posY - boss.y;
    float dist = sqrtf(dx * dx + dy * dy);

    if (boss.atk_phase == 0) {
        boss.sprite_idx = 2; // dael2 (Normal pose)
        if (boss.attack_cd > 0.0f) boss.attack_cd -= dt;

        // Chase player across the 9x9 arena
        if (dist > 1.5f) {
            float speed = 1.45f * dt;
            float vx = (dx / dist) * speed;
            float vy = (dy / dist) * speed;
            if (world_map[(int)boss.y][(int)(boss.x + vx * 2.0f)] == 0) boss.x += vx;
            if (world_map[(int)(boss.y + vy * 2.0f)][(int)boss.x] == 0) boss.y += vy;
        } else if (boss.attack_cd <= 0.0f) {
            boss.atk_phase = 1;
            boss.state_timer = 0.35f; // Wind-up duration
            boss.sprite_idx = 3;      // dael3 (Punch wind-up)
        }
    } else if (boss.atk_phase == 1) {
        boss.state_timer -= dt;
        if (boss.state_timer <= 0.0f) {
            boss.atk_phase = 2;
            boss.state_timer = 0.25f;
            boss.sprite_idx = 4;      // dael4 (Punch strike!)
            if (dist <= 1.85f) {
                player_life -= 15;
                if (player_life < 0) player_life = 0;
                damage_flash = 0.20f;
                hud_mode = HUD_MODE_LIFE;
                if (player_life <= 0) game_state = STATE_GAMEOVER;
            }
        }
    } else if (boss.atk_phase == 2) {
        boss.state_timer -= dt;
        if (boss.state_timer <= 0.0f) {
            boss.atk_phase = 0;
            boss.attack_cd = 1.1f;
            boss.sprite_idx = 2;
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
            hud_mode = HUD_MODE_LIFE;
        }
    }

    if (alive_count == 0 && !door_open) {
        door_open = 1;
        world_map[BOSS_DOOR_Y][BOSS_DOOR_X] = 0; // Opens the door at (5, 3)
        damage_flash = 0.25f;                    // Brief screen flash to alert player
    } else if (player_life <= 0) {
        game_state = STATE_GAMEOVER;
    }
}

void Engine_Update(float dt) {
    if (game_state == STATE_VICTORY || game_state == STATE_GAMEOVER) {
        if (Controls_ReadButton(BTN_FIRE)) {
            Controls_ClearAll();
            Engine_Init();
        }
        return;
    }

    // Cutscene: dael0 (0..1.0s) -> dael1 (1.0..2.0s) -> dael2 (2.0..2.8s) -> Fight!
    if (game_state == STATE_BOSS_INTRO) {
        boss.state_timer += dt;
        if (boss.state_timer < 1.0f)      boss.sprite_idx = 0; // dael0
        else if (boss.state_timer < 2.0f) boss.sprite_idx = 1; // dael1
        else if (boss.state_timer < 2.8f) boss.sprite_idx = 2; // dael2
        else {
            game_state = STATE_BOSS_FIGHT;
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

    // 3. P1: Fire weapon (Taser is free; Ferro de Solda & Capacitor use ammo)
    if (Controls_ReadButton(BTN_FIRE) && (current_weapon == 0 || player_ammo > 0)) {
        const float fire_times[NUM_WEAPONS] = { 0.24f, 0.22f, 0.28f };
        shoot_timer = fire_times[current_weapon];
        if (current_weapon > 0) {
            player_ammo--;
        }
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);
        Handle_Player_Shot();
    }

    // 4. P2: Cycle through all 3 weapons
    if (Controls_ReadButton(BTN_WEAPON)) {
        current_weapon = (current_weapon + 1) % NUM_WEAPONS;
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

    // 7. State-specific updates
    if (game_state == STATE_EXPLORE) {
        if (door_open && (int)posX == BOSS_DOOR_X && (int)posY <= BOSS_DOOR_Y) {
            Start_Boss_Intro();
            return;
        }
        Update_Enemies(dt);
    } else if (game_state == STATE_BOSS_FIGHT) {
        Update_Boss(dt);
        Update_Pickups(dt);
    }
}
void Start_Boss_Intro(void);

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

static void Render_Boss_And_Pickups(void) {
    float invDet = 1.0f / (planeX * dirY - dirX * planeY);

    // 1. Render active Health / Ammo kits (16x16)
    for (int i = 0; i < 2; i++) {
        if (!pickups[i].active) continue;
        float sx = pickups[i].x - posX;
        float sy = pickups[i].y - posY;
        float tx = invDet * (dirY * sx - dirX * sy);
        float ty = invDet * (-planeY * sx + planeX * sy);
        if (ty <= 0.2f) continue;

        int screenX = (int)((SCREEN_W / 2.0f) * (1.0f + tx / ty));
        int size = (int)fabsf((float)SCREEN_H / ty);
        if (size > 64) size = 64;
        if (size < 2) continue;

        int startY = -size / 2 + SCREEN_H / 2;
        int endY   =  size / 2 + SCREEN_H / 2;
        int startX = -size / 2 + screenX;
        int endX   =  size / 2 + screenX;
        const uint16_t *spr = pickup_sprites[pickups[i].type];

        for (int stripe = startX; stripe < endX; stripe++) {
            if (stripe < 0 || stripe >= SCREEN_W || ty >= z_buffer[stripe]) continue;
            int u = ((stripe - startX) * 16) / size;
            uint16_t mask = (1U << (15 - u));
            int y0 = (startY < 0) ? 0 : startY;
            int y1 = (endY >= SCREEN_H) ? (SCREEN_H - 1) : endY;
            for (int y = y0; y <= y1; y++) {
                int v = ((y - startY) * 16) / size;
                if (spr[v] & mask) OLED_DrawPixel(stripe, y, 1);
            }
        }
    }

    // 2. Render 24x24 Boss ("Cabeca de Lampada")
    float sx = boss.x - posX;
    float sy = boss.y - posY;
    float tx = invDet * (dirY * sx - dirX * sy);
    float ty = invDet * (-planeY * sx + planeX * sy);
    if (ty <= 0.2f) return;

    int screenX = (int)((SCREEN_W / 2.0f) * (1.0f + tx / ty));
    int size = (int)fabsf((float)SCREEN_H / ty);
    if (size > 96) size = 96;
    if (size < 2) return;

    int startY = -size / 2 + SCREEN_H / 2;
    int endY   =  size / 2 + SCREEN_H / 2;
    int startX = -size / 2 + screenX;
    int endX   =  size / 2 + screenX;
    const uint32_t *bspr = boss_sprites[boss.sprite_idx];
    uint8_t flashing = (boss.hit_timer > 0.0f);

    for (int stripe = startX; stripe < endX; stripe++) {
        if (stripe < 0 || stripe >= SCREEN_W || ty >= z_buffer[stripe]) continue;
        int u = ((stripe - startX) * 24) / size;
        if (u < 0) u = 0;
        if (u > 23) u = 23;
        uint32_t mask = (1UL << (23 - u));

        int y0 = (startY < 0) ? 0 : startY;
        int y1 = (endY >= SCREEN_H) ? (SCREEN_H - 1) : endY;
        for (int y = y0; y <= y1; y++) {
            int v = ((y - startY) * 24) / size;
            if (v < 0) v = 0;
            if (v > 23) v = 23;

            uint8_t on = (bspr[v] & mask) ? 1 : 0;
            if (on) {
                OLED_DrawPixel(stripe, y, flashing ? ((y + stripe) & 1U) : 0U);
            } else {
                uint8_t l = (u > 0)  && (bspr[v] & (1UL << (24 - u)));
                uint8_t r = (u < 23) && (bspr[v] & (1UL << (22 - u)));
                uint8_t up = (v > 0) && (bspr[v - 1] & mask);
                uint8_t dn = (v < 23)&& (bspr[v + 1] & mask);
                if (l || r || up || dn) OLED_DrawPixel(stripe, y, 1U);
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

    uint8_t frame = 0;
        if (shoot_timer > 0.12f)      frame = 1; // First half of shot
        else if (shoot_timer > 0.0f)  frame = 2; // Second half of shot

    // Damage border flash when hit by an enemy
    if (damage_flash > 0.0f) {
        OLED_DrawVertLine(0, 0, 63, 1);
        OLED_DrawVertLine(127, 0, 63, 1);
    }

    // Custom 16x16 weapon sprite scaled 2x (32x32) at bottom-center
        int recoil = (shoot_timer > 0.0f) ? 3 : 0;
        int start_x = 48;          // (128 - 32) / 2
        int start_y = 32 + recoil; // Bottom of 64px screen + kickback

        const uint16_t *spr = weapon_sprites[current_weapon][frame];

        for (int ty = 0; ty < 16; ty++) {
            for (int tx = 0; tx < 16; tx++) {
                uint16_t mask = (1U << (15 - tx));
                uint8_t on = (spr[ty] & mask) ? 1 : 0;

                uint8_t draw = 0;
                uint8_t color = 1;

                if (on) {
                    draw = 1;
                    color = 1; // White weapon pixel
                } else {
                    // Black outline around the gun so white brick walls don't blend into it
                    uint8_t l = (tx > 0)  && (spr[ty] & (1U << (16 - tx)));
                    uint8_t r = (tx < 15) && (spr[ty] & (1U << (14 - tx)));
                    uint8_t u = (ty > 0)  && (spr[ty - 1] & mask);
                    uint8_t d = (ty < 15) && (spr[ty + 1] & mask);
                    if (l || r || u || d) {
                        draw = 1;
                        color = 0;
                    }
                }

                if (draw) {
                    int px = start_x + tx * 2;
                    int py = start_y + ty * 2;
                    for (int dy = 0; dy < 2; dy++) {
                        for (int dx = 0; dx < 2; dx++) {
                            int sx = px + dx;
                            int sy = py + dy;
                            if (sx >= 0 && sx < SCREEN_W && sy >= 0 && sy < SCREEN_H) {
                                OLED_DrawPixel(sx, sy, color);
                            }
                        }
                    }
                }
            }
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
		if (game_state == STATE_VICTORY)  { Draw_End_Banner(1); return; }
	    if (game_state == STATE_GAMEOVER) { Draw_End_Banner(0); return; }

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
                if (lineHeight < 1) lineHeight = 1;
                int drawStart = -lineHeight / 2 + SCREEN_H / 2;
                int drawEnd   =  lineHeight / 2 + SCREEN_H / 2;

                // Calculate exact horizontal hit position on the wall (0.0 to 1.0)
                float wallX = (side == 0) ? (posY + perpWallDist * rayDirY)
                                          : (posX + perpWallDist * rayDirX);
                wallX -= floorf(wallX);

                int texX = (int)(wallX * 16.0f);
                if (texX < 0) texX = 0;
                if (texX > 15) texX = 15;
                uint16_t wall_mask = (1U << (15 - texX));

                int y0 = (drawStart < 0) ? 0 : drawStart;
                int y1 = (drawEnd >= SCREEN_H) ? (SCREEN_H - 1) : drawEnd;

                for (int y = y0; y <= y1; y++) {
                    int texY = ((y - drawStart) * 16) / lineHeight;
                    if (texY < 0) texY = 0;
                    if (texY > 15) texY = 15;

                    if (wall_brick[texY] & wall_mask) {
                        // Side 0: solid bricks; Side 1: dithered bricks for 3D corner contrast
                        if (side == 0 || ((x + y) & 1U)) {
                            OLED_DrawPixel(x, y, 1);
                        }
                    }
                }
    }
    // 2. Render billboard enemies clipped by z_buffer[]
    if (game_state == STATE_EXPLORE) {
            Render_Enemies();
        } else if (game_state == STATE_BOSS_INTRO || game_state == STATE_BOSS_FIGHT) {
            Render_Boss_And_Pickups();
        }

    // 3. Draw crosshair and weapon overlay
    Draw_HUD_And_Weapon();

    OLED_Update();
}

void Engine_UpdateMatrixMap(void) {
    if (game_state == STATE_BOSS_INTRO || game_state == STATE_BOSS_FIGHT) {
        MatrixMap_ShowBossHP(boss.hp);
        return;
    }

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
