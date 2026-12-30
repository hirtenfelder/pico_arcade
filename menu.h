#ifndef PICO_GAMES_MENU_H
#define PICO_GAMES_MENU_H

#include <stddef.h>

#include "game.h"

#define MENU_GAME_OVER_ANIMATION_SECONDS 0.8f

void menu_draw(size_t selected_game_index, const game_t *const *games,
               size_t game_count);
void menu_draw_game_over(const game_t *game);
void menu_draw_game_over_animation(const game_t *game, float elapsed_seconds);
void menu_draw_return(void);

#endif
