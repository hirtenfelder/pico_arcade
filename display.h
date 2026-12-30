#ifndef PICO_GAMES_DISPLAY_H
#define PICO_GAMES_DISPLAY_H

#include <stdint.h>

void display_init(void);
void display_frame(void);
void display_dim_region(int x, int y, int width, int height);

#endif
