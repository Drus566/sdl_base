// game.h
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <stdbool.h>

typedef int8_t  s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef float  f32;
typedef double f64;

typedef s32 b32;

#define ArrayCount(Array) (sizeof(Array) / sizeof((Array)[0]))
#define Kilobytes(Value) ((Value)*1024LL)
#define Megabytes(Value) (Kilobytes(Value)*1024LL)
#define Gigabytes(Value) (Megabytes(Value)*1024LL)

#define Assert(Expression) if(!(Expression)) {*(int *)0 = 0;}

#define MAX_UNITS 256
#define MAP_SIZE 64
#define TILE_SIZE 40

typedef enum {
    UnitType_None,
    UnitType_Worker,
    UnitType_Soldier,
    UnitType_Archer,
    UnitType_Count
} unit_type;

typedef enum {
    TileType_Grass,
    TileType_Water,
    TileType_Forest,
    TileType_Mountain,
    TileType_Count
} tile_type;

typedef struct {
    s32 x;
    s32 y;
} v2i;

typedef struct {
    s32 x;
    s32 y;
    s32 z;
} v3i;

typedef struct {
    unit_type type;
    v2i pos;
    v2i target_pos;
    s32 health;
    s32 max_health;
    s32 player_id;
    b32 selected;
    b32 moving;
    f32 move_t;
} unit;

typedef struct {
    tile_type type;
    b32 walkable;
    s32 movement_cost;
} tile;

typedef struct {
    tile tiles[MAP_SIZE][MAP_SIZE];
    s32 width;
    s32 height;
} game_map;

typedef struct {
    unit units[MAX_UNITS];
    s32 unit_count;
    
    game_map map;
    
    s32 selected_unit_index;
    s32 player_resources;
    s32 frame_count;
    
    b32 running;
    b32 initialized;
} game_state;

// Platform layer must implement these
void platform_fill_rect(s32 x, s32 y, s32 w, s32 h, u32 color);
void platform_draw_rect(s32 x, s32 y, s32 w, s32 h, u32 color);
void platform_draw_line(s32 x1, s32 y1, s32 x2, s32 y2, u32 color);
void platform_draw_text(s32 x, s32 y, const char* text, u32 color);

// Game functions
void game_update_and_render(game_state* state, f32 dt, v2i mouse_pos, b32 mouse_click_left, b32 mouse_click_right);

#endif // GAME_H
