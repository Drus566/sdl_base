// platform_layer.c - SDL3 specific implementation
#include "game.h"
#include <SDL3/SDL.h>
#include <stdio.h>

static SDL_Window* global_window;
static SDL_Renderer* global_renderer;
static game_state global_game_state;

void platform_fill_rect(s32 x, s32 y, s32 w, s32 h, u32 color) {
    SDL_FRect rect = { (f32)x, (f32)y, (f32)w, (f32)h };
    
    u8 r = (color >> 16) & 0xFF;
    u8 g = (color >> 8) & 0xFF;
    u8 b = color & 0xFF;
    u8 a = (color >> 24) & 0xFF;
    
    SDL_SetRenderDrawColor(global_renderer, r, g, b, a);
    SDL_RenderFillRect(global_renderer, &rect);
}

void platform_draw_rect(s32 x, s32 y, s32 w, s32 h, u32 color) {
    SDL_FRect rect = { (f32)x, (f32)y, (f32)w, (f32)h };
    
    u8 r = (color >> 16) & 0xFF;
    u8 g = (color >> 8) & 0xFF;
    u8 b = color & 0xFF;
    u8 a = (color >> 24) & 0xFF;
    
    SDL_SetRenderDrawColor(global_renderer, r, g, b, a);
    SDL_RenderRect(global_renderer, &rect);
}

void platform_draw_line(s32 x1, s32 y1, s32 x2, s32 y2, u32 color) {
    u8 r = (color >> 16) & 0xFF;
    u8 g = (color >> 8) & 0xFF;
    u8 b = color & 0xFF;
    u8 a = (color >> 24) & 0xFF;
    
    SDL_SetRenderDrawColor(global_renderer, r, g, b, a);
    SDL_RenderLine(global_renderer, (f32)x1, (f32)y1, (f32)x2, (f32)y2);
}

void platform_draw_text(s32 x, s32 y, const char* text, u32 color) {
    // Simple placeholder - in real implementation use SDL_ttf or bitmap font
    // For now, just print to console for debugging
    printf("TEXT: %s at (%d, %d)\n", text, x, y);
    
    // You can implement simple bitmap font rendering here
    // This is where you'd draw each character from a texture atlas
}

int main(int argc, char* argv[]) {
    if(SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        return 1;
    }
    
    s32 screen_width = MAP_SIZE * TILE_SIZE;
    s32 screen_height = MAP_SIZE * TILE_SIZE;
    
    global_window = SDL_CreateWindow("RTS Game - Handmade Style", 
                                   screen_width, screen_height, 
                                   SDL_WINDOW_RESIZABLE);
    if(!global_window) {
        fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    
    global_renderer = SDL_CreateRenderer(global_window, NULL);
    if(!global_renderer) {
        fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(global_window);
        SDL_Quit();
        return 1;
    }
    
    u64 perf_frequency = SDL_GetPerformanceFrequency();
    u64 last_counter = SDL_GetPerformanceCounter();
    
    b32 running = true;
    while(running) {
        v2i mouse_pos = {0, 0};
        b32 mouse_click_left = false;
        b32 mouse_click_right = false;
        
        SDL_Event event;
        while(SDL_PollEvent(&event)) {
            switch(event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
                    
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    SDL_GetMouseState(&mouse_pos.x, &mouse_pos.y);
                    if(event.button.button == SDL_BUTTON_LEFT) {
                        mouse_click_left = true;
                    } else if(event.button.button == SDL_BUTTON_RIGHT) {
                        mouse_click_right = true;
                    }
                    break;
                    
                case SDL_EVENT_KEY_DOWN:
                    if(event.key.key == SDLK_ESCAPE) {
                        running = false;
                    }
                    break;
                    
                case SDL_EVENT_MOUSE_MOTION:
                    SDL_GetMouseState(&mouse_pos.x, &mouse_pos.y);
                    break;
            }
        }
        
        u64 end_counter = SDL_GetPerformanceCounter();
        u64 counter_elapsed = end_counter - last_counter;
        f32 dt = (f32)counter_elapsed / (f32)perf_frequency;
        last_counter = end_counter;
        
        if(dt > 0.25f) {
            dt = 0.25f;
        }
        
        SDL_SetRenderDrawColor(global_renderer, 0, 0, 0, 255);
        SDL_RenderClear(global_renderer);
        
        game_update_and_render(&global_game_state, dt, mouse_pos, mouse_click_left, mouse_click_right);
        
        SDL_RenderPresent(global_renderer);
        
        SDL_Delay(1);
    }
    
    SDL_DestroyRenderer(global_renderer);
    SDL_DestroyWindow(global_window);
    SDL_Quit();
    
    return 0;
}
