#pragma once
#include "profiles.h"
#include <stdint.h>
#define UI_W 1280
#define UI_H 720
typedef struct { const Profiles *list; int selected; const char *message; } Ui;
int ui_init(const void *font, size_t size);              // 0 when the font works
void ui_draw(const Ui *ui, uint32_t *pixels, int stride); // RGBA8888, stride in pixels
int ui_row_at(const Ui *ui, int x, int y);               // profile under a touch, or -1
