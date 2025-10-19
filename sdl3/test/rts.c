#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>

#define SCREEN_WIDTH 1024
#define SCREEN_HEIGHT 768
#define MAP_SIZE 20
#define TILE_SIZE 40

// Типы юнитов
typedef enum {
    UNIT_WORKER,
    UNIT_SOLDIER,
    UNIT_BUILDING
} UnitType;

// Структура юнита
typedef struct {
    int x, y;
    UnitType type;
    int health;
    int player; // 0 - нейтральный, 1 - игрок, 2 - враг
    bool selected;
    int targetX, targetY;
    bool moving;
} Unit;

// Структура игры
typedef struct {
    SDL_Window* window;
    SDL_Renderer* renderer;
    Unit units[50];
    int unitCount;
    int map[MAP_SIZE][MAP_SIZE];
    int selectedUnit;
    bool running;
    int resources;
} Game;

// Инициализация игры
bool game_init(Game* game) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL_Init Error: %s\n", SDL_GetError());
        return false;
    }

    game->window = SDL_CreateWindow("RTS Game SDL3", 
                                   SCREEN_WIDTH, SCREEN_HEIGHT, 
                                   SDL_WINDOW_RESIZABLE);
    if (!game->window) {
        printf("SDL_CreateWindow Error: %s\n", SDL_GetError());
        SDL_Quit();
        return false;
    }

    game->renderer = SDL_CreateRenderer(game->window, NULL);
    if (!game->renderer) {
        printf("SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(game->window);
        SDL_Quit();
        return false;
    }

    // Инициализация карты (0 - трава, 1 - вода, 2 - лес)
    for (int y = 0; y < MAP_SIZE; y++) {
        for (int x = 0; x < MAP_SIZE; x++) {
            game->map[y][x] = (x + y) % 5 == 0 ? 1 : (x * y) % 7 == 0 ? 2 : 0;
        }
    }

    // Создание юнитов
    game->unitCount = 0;
    
    // Рабочие игрока
    for (int i = 0; i < 3; i++) {
        game->units[game->unitCount] = (Unit){2 + i, 2, UNIT_WORKER, 100, 1, false, 0, 0, false};
        game->unitCount++;
    }
    
    // Солдаты игрока
    for (int i = 0; i < 2; i++) {
        game->units[game->unitCount] = (Unit){2 + i, 4, UNIT_SOLDIER, 150, 1, false, 0, 0, false};
        game->unitCount++;
    }
    
    // Вражеские юниты
    for (int i = 0; i < 4; i++) {
        game->units[game->unitCount] = (Unit){15 + i, 15, UNIT_SOLDIER, 150, 2, false, 0, 0, false};
        game->unitCount++;
    }

    game->selectedUnit = -1;
    game->resources = 1000;
    game->running = true;

    return true;
}

// Отрисовка карты
void render_map(Game* game) {
    for (int y = 0; y < MAP_SIZE; y++) {
        for (int x = 0; x < MAP_SIZE; x++) {
            SDL_FRect tile = {x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE};
            
            switch (game->map[y][x]) {
                case 0: // Трава
                    SDL_SetRenderDrawColor(game->renderer, 100, 200, 100, 255);
                    break;
                case 1: // Вода
                    SDL_SetRenderDrawColor(game->renderer, 50, 100, 255, 255);
                    break;
                case 2: // Лес
                    SDL_SetRenderDrawColor(game->renderer, 50, 150, 50, 255);
                    break;
            }
            SDL_RenderFillRect(game->renderer, &tile);
            
            // Сетка
            SDL_SetRenderDrawColor(game->renderer, 50, 50, 50, 255);
            SDL_RenderRect(game->renderer, &tile);
        }
    }
}

// Отрисовка юнитов
void render_units(Game* game) {
    for (int i = 0; i < game->unitCount; i++) {
        Unit* unit = &game->units[i];
        SDL_FRect rect = {
            unit->x * TILE_SIZE + 2,
            unit->y * TILE_SIZE + 2,
            TILE_SIZE - 4,
            TILE_SIZE - 4
        };

        // Цвет в зависимости от типа и владельца
        if (unit->player == 1) { // Игрок
            if (unit->type == UNIT_WORKER) {
                SDL_SetRenderDrawColor(game->renderer, 255, 255, 0, 255); // Желтый
            } else {
                SDL_SetRenderDrawColor(game->renderer, 0, 0, 255, 255); // Синий
            }
        } else { // Враг
            SDL_SetRenderDrawColor(game->renderer, 255, 0, 0, 255); // Красный
        }

        SDL_RenderFillRect(game->renderer, &rect);

        // Выделение выбранного юнита
        if (unit->selected) {
            SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255);
            SDL_RenderRect(game->renderer, &rect);
            
            // Полоска здоровья
            SDL_FRect healthBar = {
                rect.x,
                rect.y - 5,
                rect.w * (unit->health / 150.0f),
                3
            };
            SDL_SetRenderDrawColor(game->renderer, 0, 255, 0, 255);
            SDL_RenderFillRect(game->renderer, &healthBar);
        }

        // Путь движения
        if (unit->moving) {
            SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 100);
            SDL_RenderLine(game->renderer,
                unit->x * TILE_SIZE + TILE_SIZE/2,
                unit->y * TILE_SIZE + TILE_SIZE/2,
                unit->targetX * TILE_SIZE + TILE_SIZE/2,
                unit->targetY * TILE_SIZE + TILE_SIZE/2
            );
        }
    }
}

// Отрисовка интерфейса
void render_ui(Game* game) {
    // Панель ресурсов
    SDL_FRect panel = {0, SCREEN_HEIGHT - 60, SCREEN_WIDTH, 60};
    SDL_SetRenderDrawColor(game->renderer, 40, 40, 40, 255);
    SDL_RenderFillRect(game->renderer, &panel);

    // Информация о выбранном юните
    if (game->selectedUnit >= 0) {
        Unit* unit = &game->units[game->selectedUnit];
        char info[100];
        snprintf(info, sizeof(info), "Selected: %s HP: %d", 
                 unit->type == UNIT_WORKER ? "Worker" : "Soldier", 
                 unit->health);
        
        // Здесь можно добавить отрисовку текста с помощью SDL_ttf
    }

    // Ресурсы
    char resources[50];
    snprintf(resources, sizeof(resources), "Resources: %d", game->resources);
}

// Обработка клика по юниту
void handle_unit_click(Game* game, int mouseX, int mouseY) {
    int tileX = mouseX / TILE_SIZE;
    int tileY = mouseY / TILE_SIZE;

    // Снимаем выделение со всех юнитов
    for (int i = 0; i < game->unitCount; i++) {
        game->units[i].selected = false;
    }
    game->selectedUnit = -1;

    // Ищем юнита под курсором
    for (int i = 0; i < game->unitCount; i++) {
        if (game->units[i].x == tileX && game->units[i].y == tileY && game->units[i].player == 1) {
            game->units[i].selected = true;
            game->selectedUnit = i;
            break;
        }
    }
}

// Обработка команды движения
void handle_move_command(Game* game, int mouseX, int mouseY) {
    if (game->selectedUnit >= 0) {
        Unit* unit = &game->units[game->selectedUnit];
        unit->targetX = mouseX / TILE_SIZE;
        unit->targetY = mouseY / TILE_SIZE;
        unit->moving = true;
    }
}

// Обновление движения юнитов
void update_units(Game* game) {
    for (int i = 0; i < game->unitCount; i++) {
        Unit* unit = &game->units[i];
        
        if (unit->moving) {
            // Простое движение к цели
            if (unit->x < unit->targetX) unit->x++;
            else if (unit->x > unit->targetX) unit->x--;
            
            if (unit->y < unit->targetY) unit->y++;
            else if (unit->y > unit->targetY) unit->y--;
            
            // Если достигли цели
            if (unit->x == unit->targetX && unit->y == unit->targetY) {
                unit->moving = false;
            }
        }
    }
}

// Основной игровой цикл
void game_loop(Game* game) {
    while (game->running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    game->running = false;
                    break;
                    
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        handle_unit_click(game, event.button.x, event.button.y);
                    } else if (event.button.button == SDL_BUTTON_RIGHT) {
                        handle_move_command(game, event.button.x, event.button.y);
                    }
                    break;
                    
                case SDL_EVENT_KEY_DOWN:
                    if (event.key.key == SDLK_ESCAPE) {
                        game->running = false;
                    }
                    break;
            }
        }

        // Обновление игры
        update_units(game);

        // Отрисовка
        SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 255);
        SDL_RenderClear(game->renderer);

        render_map(game);
        render_units(game);
        render_ui(game);

        SDL_RenderPresent(game->renderer);
        SDL_Delay(16); // ~60 FPS
    }
}

// Очистка ресурсов
void game_cleanup(Game* game) {
    SDL_DestroyRenderer(game->renderer);
    SDL_DestroyWindow(game->window);
    SDL_Quit();
}

int main(int argc, char* argv[]) {
    Game game;
    
    if (!game_init(&game)) {
        return 1;
    }
    
    game_loop(&game);
    game_cleanup(&game);
    
    return 0;
}