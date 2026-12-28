#pragma once
#include "mods.h"
#include <stdint.h>
#define UI_W 1280
#define UI_H 720
typedef struct { const Mods *mods; int selected, farms; const char *message; } Ui; // selected: 0 is the play button, then the mods
int ui_init(const void *font, size_t size);              // 0 when the font works
void ui_draw(const Ui *ui, uint32_t *pixels, int stride); // RGBA8888, stride in pixels
int ui_item_at(const Ui *ui, int x, int y);              // 0 for the play button, 1.. for a mod, -1 for nothing
