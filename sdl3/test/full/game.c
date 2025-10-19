// game.c
#include "game.h"
#include <math.h>
#include <stdio.h>

static u32 get_tile_color(tile_type type) {
    switch(type) {
        case TileType_Grass:    return 0xFF64C864;
        case TileType_Water:    return 0xFF3264C8;
        case TileType_Forest:   return 0xFF329632;
        case TileType_Mountain: return 0xFF969696;
        default:                return 0xFF000000;
    }
}

static u32 get_unit_color(unit* u) {
    switch(u->player_id) {
        case 1: {
            switch(u->type) {
                case UnitType_Worker:  return 0xFFFFFF00;
                case UnitType_Soldier: return 0xFF0000FF;
                case UnitType_Archer:  return 0xFF00FFFF;
                default:               return 0xFFFFFFFF;
            }
        } break;
        
        case 2: {
            return 0xFFFF0000;
        } break;
        
        default: {
            return 0xFF808080;
        } break;
    }
}

static b32 is_position_valid(v2i pos) {
    return (pos.x >= 0 && pos.x < MAP_SIZE && 
            pos.y >= 0 && pos.y < MAP_SIZE);
}

static b32 is_tile_walkable(game_map* map, v2i pos) {
    if(!is_position_valid(pos)) return false;
    return map->tiles[pos.y][pos.x].walkable;
}

static void initialize_map(game_map* map) {
    map->width = MAP_SIZE;
    map->height = MAP_SIZE;
    
    for(s32 y = 0; y < MAP_SIZE; ++y) {
        for(s32 x = 0; x < MAP_SIZE; ++x) {
            tile* t = &map->tiles[y][x];
            
            t->type = TileType_Grass;
            t->walkable = true;
            t->movement_cost = 1;
            
            if((x + y * 3) % 20 == 0) {
                t->type = TileType_Water;
                t->walkable = false;
                t->movement_cost = 0;
            }
            
            if((x * y) % 17 == 0 && (x + y) % 7 == 0) {
                t->type = TileType_Forest;
                t->walkable = true;
                t->movement_cost = 2;
            }
            
            if(x < 3 || x >= MAP_SIZE - 3 || y < 3 || y >= MAP_SIZE - 3) {
                t->type = TileType_Mountain;
                t->walkable = false;
                t->movement_cost = 0;
            }
        }
    }
}

static unit* create_unit(game_state* state, unit_type type, v2i pos, s32 player_id) {
    if(state->unit_count >= MAX_UNITS) return 0;
    
    unit* u = &state->units[state->unit_count++];
    
    u->type = type;
    u->pos = pos;
    u->target_pos = pos;
    u->player_id = player_id;
    u->selected = false;
    u->moving = false;
    u->move_t = 0.0f;
    
    switch(type) {
        case UnitType_Worker:
            u->max_health = 80;
            break;
        case UnitType_Soldier:
            u->max_health = 150;
            break;
        case UnitType_Archer:
            u->max_health = 100;
            break;
        default:
            u->max_health = 100;
            break;
    }
    
    u->health = u->max_health;
    
    return u;
}

static void initialize_game(game_state* state) {
    if(state->initialized) return;
    
    state->unit_count = 0;
    state->selected_unit_index = -1;
    state->player_resources = 1000;
    state->frame_count = 0;
    state->running = true;
    
    initialize_map(&state->map);
    
    create_unit(state, UnitType_Worker,  (v2i){5, 5}, 1);
    create_unit(state, UnitType_Worker,  (v2i){7, 5}, 1);
    create_unit(state, UnitType_Soldier, (v2i){5, 7}, 1);
    create_unit(state, UnitType_Soldier, (v2i){7, 7}, 1);
    create_unit(state, UnitType_Archer,  (v2i){6, 9}, 1);
    
    create_unit(state, UnitType_Soldier, (v2i){15, 15}, 2);
    create_unit(state, UnitType_Soldier, (v2i){17, 15}, 2);
    create_unit(state, UnitType_Archer,  (v2i){16, 17}, 2);
    
    state->initialized = true;
}

static void update_unit_movement(game_state* state, unit* u, f32 dt) {
    if(!u->moving) return;
    
    if(u->move_t < 1.0f) {
        u->move_t += 2.0f * dt;
        
        if(u->move_t >= 1.0f) {
            u->pos = u->target_pos;
            u->moving = false;
            u->move_t = 0.0f;
        }
    }
}

static v2i get_interpolated_position(unit* u) {
    if(!u->moving) return u->pos;
    
    f32 t = u->move_t;
    t = 1.0f - (1.0f - t) * (1.0f - t);
    
    v2i result;
    result.x = (s32)(u->pos.x + (u->target_pos.x - u->pos.x) * t);
    result.y = (s32)(u->pos.y + (u->target_pos.y - u->pos.y) * t);
    
    return result;
}

static void handle_unit_selection(game_state* state, v2i click_pos) {
    v2i tile_pos;
    tile_pos.x = click_pos.x / TILE_SIZE;
    tile_pos.y = click_pos.y / TILE_SIZE;
    
    for(s32 i = 0; i < state->unit_count; ++i) {
        state->units[i].selected = false;
    }
    state->selected_unit_index = -1;
    
    for(s32 i = state->unit_count - 1; i >= 0; --i) {
        unit* u = &state->units[i];
        v2i interp_pos = get_interpolated_position(u);
        
        if(interp_pos.x == tile_pos.x && interp_pos.y == tile_pos.y && u->player_id == 1) {
            u->selected = true;
            state->selected_unit_index = i;
            break;
        }
    }
}

static void handle_move_command(game_state* state, v2i click_pos) {
    if(state->selected_unit_index < 0) return;
    
    unit* u = &state->units[state->selected_unit_index];
    v2i target_tile;
    target_tile.x = click_pos.x / TILE_SIZE;
    target_tile.y = click_pos.y / TILE_SIZE;
    
    if(!is_tile_walkable(&state->map, target_tile)) return;
    
    b32 tile_occupied = false;
    for(s32 i = 0; i < state->unit_count; ++i) {
        if(i == state->selected_unit_index) continue;
        
        unit* other = &state->units[i];
        v2i other_pos = get_interpolated_position(other);
        
        if(other_pos.x == target_tile.x && other_pos.y == target_tile.y) {
            tile_occupied = true;
            break;
        }
    }
    
    if(!tile_occupied) {
        u->target_pos = target_tile;
        u->moving = true;
        u->move_t = 0.0f;
    }
}

static void render_map(game_state* state) {
    game_map* map = &state->map;
    
    for(s32 y = 0; y < map->height; ++y) {
        for(s32 x = 0; x < map->width; ++x) {
            tile* t = &map->tiles[y][x];
            u32 color = get_tile_color(t->type);
            
            s32 screen_x = x * TILE_SIZE;
            s32 screen_y = y * TILE_SIZE;
            
            platform_fill_rect(screen_x, screen_y, TILE_SIZE, TILE_SIZE, color);
            platform_draw_rect(screen_x, screen_y, TILE_SIZE, TILE_SIZE, 0xFF404040);
        }
    }
}

static void render_units(game_state* state) {
    for(s32 i = 0; i < state->unit_count; ++i) {
        unit* u = &state->units[i];
        v2i interp_pos = get_interpolated_position(u);
        
        s32 screen_x = interp_pos.x * TILE_SIZE + 2;
        s32 screen_y = interp_pos.y * TILE_SIZE + 2;
        s32 size = TILE_SIZE - 4;
        
        u32 color = get_unit_color(u);
        platform_fill_rect(screen_x, screen_y, size, size, color);
        
        if(u->selected) {
            platform_draw_rect(screen_x - 1, screen_y - 1, size + 2, size + 2, 0xFFFFFFFF);
            
            f32 health_ratio = (f32)u->health / (f32)u->max_health;
            s32 health_width = (s32)((size - 4) * health_ratio);
            
            u32 health_color = 0xFF00FF00;
            if(health_ratio < 0.3f) health_color = 0xFFFF0000;
            else if(health_ratio < 0.6f) health_color = 0xFFFFFF00;
            
            platform_fill_rect(screen_x + 2, screen_y - 6, health_width, 3, health_color);
            
            if(u->moving) {
                s32 start_x = screen_x + size/2;
                s32 start_y = screen_y + size/2;
                s32 end_x = u->target_pos.x * TILE_SIZE + TILE_SIZE/2;
                s32 end_y = u->target_pos.y * TILE_SIZE + TILE_SIZE/2;
                
                platform_draw_line(start_x, start_y, end_x, end_y, 0x80FFFFFF);
            }
        }
    }
}

static void render_ui(game_state* state) {
    s32 screen_width = MAP_SIZE * TILE_SIZE;
    s32 screen_height = MAP_SIZE * TILE_SIZE;
    
    s32 panel_height = 80;
    s32 panel_y = screen_height - panel_height;
    
    platform_fill_rect(0, panel_y, screen_width, panel_height, 0x80202020);
    platform_draw_rect(0, panel_y, screen_width, panel_height, 0xFF404040);
    
    char resources_text[64];
    snprintf(resources_text, sizeof(resources_text), "Resources: %d", state->player_resources);
    platform_draw_text(10, panel_y + 10, resources_text, 0xFFFFFFFF);
    
    if(state->selected_unit_index >= 0) {
        unit* u = &state->units[state->selected_unit_index];
        
        char unit_info[128];
        const char* type_names[] = {"None", "Worker", "Soldier", "Archer"};
        snprintf(unit_info, sizeof(unit_info), "Selected: %s | HP: %d/%d | Pos: (%d,%d)", 
                 type_names[u->type], u->health, u->max_health, u->pos.x, u->pos.y);
        
        platform_draw_text(10, panel_y + 30, unit_info, 0xFFFFFFFF);
    }
    
    char frame_text[32];
    snprintf(frame_text, sizeof(frame_text), "Frame: %d", state->frame_count);
    platform_draw_text(screen_width - 100, 10, frame_text, 0xFFFFFFFF);
}

void game_update_and_render(game_state* state, f32 dt, v2i mouse_pos, b32 mouse_click_left, b32 mouse_click_right) {
    if(!state->initialized) {
        initialize_game(state);
    }
    
    state->frame_count++;
    
    if(mouse_click_left) {
        handle_unit_selection(state, mouse_pos);
    }
    
    if(mouse_click_right) {
        handle_move_command(state, mouse_pos);
    }
    
    for(s32 i = 0; i < state->unit_count; ++i) {
        update_unit_movement(state, &state->units[i], dt);
    }
    
    render_map(state);
    render_units(state);
    render_ui(state);
}

