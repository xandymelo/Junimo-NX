#include "ui.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <math.h>
#include <stdio.h>
#include <string.h>

#define ROWS 3
#define ROW_X 96
#define ROW_Y 186
#define ROW_W (UI_W - 2 * ROW_X)
#define ROW_H 124
#define ROW_STEP 144
enum { SKY_TOP = 0x16243d, SKY_LOW = 0x2f5d62, CARD = 0x22384d, CARD_ON = 0xf4e3b8, INK = 0x3a2a1c, INK_SOFT = 0x7a6248, PAPER = 0xf7efdc, PAPER_SOFT = 0xb4c4c8, GOLD = 0xe9a23b, LEAF = 0x6fae5c, RED = 0x9c3b34 };

static FT_Library lib; static FT_Face face;
static uint32_t *px; static int row_len;

int ui_init(const void *font, size_t size) { return FT_Init_FreeType(&lib) || FT_New_Memory_Face(lib, font, (FT_Long)size, 0, &face); }

static void blend(int x, int y, uint32_t rgb, float a)
{
    if (x < 0 || y < 0 || x >= UI_W || y >= UI_H || a <= 0) return;
    if (a > 1) a = 1;
    uint32_t *p = &px[y * row_len + x], o = 0xff000000u;
    for (int i = 0; i < 3; i++) { int from = (*p >> (8 * i)) & 255, to = (rgb >> (16 - 8 * i)) & 255; o |= (uint32_t)(from + (to - from) * a + .5f) << (8 * i); }
    *p = o;
}
static void round_rect(int x, int y, int w, int h, float r, uint32_t rgb, float a)
{
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) {
        float dx = fmaxf(fmaxf(x + r - (i + .5f), i + .5f - (x + w - r)), 0), dy = fmaxf(fmaxf(y + r - (j + .5f), j + .5f - (y + h - r)), 0);
        blend(i, j, rgb, a * fminf(1, fmaxf(0, r - sqrtf(dx * dx + dy * dy) + .5f)));
    }
}
static unsigned next_char(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s; unsigned c = *p++; int more = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0;
    if (more) c &= 0x3f >> more;
    while (more-- && (*p & 0xc0) == 0x80) c = c << 6 | (*p++ & 0x3f);
    *s = (const char *)p; return c;
}
static int text_width(const char *s, int size) { int w = 0; FT_Set_Pixel_Sizes(face, 0, size); while (*s) if (!FT_Load_Char(face, next_char(&s), FT_LOAD_DEFAULT)) w += face->glyph->advance.x >> 6; return w; }
// y is the base line. Text wider than max ends in "...".
static int text(int x, int y, int size, uint32_t rgb, int max, const char *s)
{
    int cut = text_width(s, size) > max, room = max - (cut ? text_width("...", size) : 0), start = x;
    FT_Set_Pixel_Sizes(face, 0, size);
    for (int dots = 0; *s || (cut && !dots);) {
        if (!*s) { s = "..."; dots = 1; room = max; }
        if (FT_Load_Char(face, next_char(&s), FT_LOAD_RENDER)) continue;
        FT_GlyphSlot g = face->glyph;
        if (cut && !dots && x - start + (g->advance.x >> 6) > room) { s = "..."; dots = 1; room = max; continue; }
        for (unsigned j = 0; j < g->bitmap.rows; j++) for (unsigned i = 0; i < g->bitmap.width; i++) blend(x + g->bitmap_left + (int)i, y - g->bitmap_top + (int)j, rgb, g->bitmap.buffer[(int)j * g->bitmap.pitch + (int)i] / 255.f);
        x += g->advance.x >> 6;
        if (dots && !*s) break;
    }
    return x;
}
static int first_row(const Ui *u) { int f = u->selected - ROWS + 1; return f > 0 ? f : 0; }
static int hint(int x, const char *button, const char *what)
{
    round_rect(x, 652, 34, 34, 17, PAPER, 1); text(x + (34 - text_width(button, 22)) / 2, 677, 22, SKY_TOP, 40, button);
    return text(x + 46, 677, 22, PAPER, 500, what) + 40;
}

void ui_draw(const Ui *u, uint32_t *pixels, int stride)
{
    px = pixels; row_len = stride;
    for (int y = 0; y < UI_H; y++) { uint32_t c = 0xff000000u; float t = (float)y / UI_H; for (int i = 0; i < 3; i++) { int a = (SKY_TOP >> (16 - 8 * i)) & 255, b = (SKY_LOW >> (16 - 8 * i)) & 255; c |= (uint32_t)(a + (b - a) * t) << (8 * i); } for (int x = 0; x < UI_W; x++) px[y * row_len + x] = c; }
    text(ROW_X, 92, 44, PAPER, ROW_W, "Qual Stardew você quer jogar?");
    text(ROW_X, 134, 22, PAPER_SOFT, ROW_W, "Cada perfil tem seus próprios mods e fazendas.");
    int first = first_row(u);
    for (int r = 0; r < ROWS && first + r < u->list->count; r++) {
        const Profile *p = &u->list->items[first + r]; int y = ROW_Y + r * ROW_STEP, on = first + r == u->selected; char line[96];
        if (on) round_rect(ROW_X - 5, y - 5, ROW_W + 10, ROW_H + 10, 21, GOLD, 1);
        round_rect(ROW_X, y, ROW_W, ROW_H, 16, on ? CARD_ON : CARD, 1);
        round_rect(ROW_X + 24, y + 26, 8, ROW_H - 52, 4, on ? LEAF : PAPER_SOFT, on ? 1 : .5f);
        text(ROW_X + 56, y + 54, 34, on ? INK : PAPER, 700, p->name);
        text(ROW_X + 56, y + 92, 21, on ? INK_SOFT : PAPER_SOFT, 700, p->about);
        snprintf(line, sizeof line, p->mod_count == 1 ? "%d mod" : "%d mods", p->mod_count); text(ROW_X + ROW_W - 32 - text_width(line, 22), y + 54, 22, on ? INK : PAPER, 300, line);
        snprintf(line, sizeof line, p->save_count == 1 ? "%d fazenda" : "%d fazendas", p->save_count); text(ROW_X + ROW_W - 32 - text_width(line, 22), y + 90, 22, on ? INK_SOFT : PAPER_SOFT, 300, line);
    }
    if (!u->list->count) text(ROW_X, 300, 28, PAPER, ROW_W, "Nenhum perfil encontrado em /switch/smapi-nx/profiles");
    if (u->list->count > ROWS) { char line[32]; snprintf(line, sizeof line, "%d de %d", u->selected + 1, u->list->count); text(ROW_X + ROW_W - text_width(line, 22), 134, 22, PAPER_SOFT, 200, line); }
    if (u->message) { round_rect(ROW_X, 606, ROW_W, 38, 12, RED, 1); text(ROW_X + 20, 632, 22, PAPER, ROW_W - 40, u->message); }
    int x = ROW_X; if (u->list->count) x = hint(x, "A", "Jogar"); hint(x, "B", "Sair");
}
int ui_row_at(const Ui *u, int x, int y)
{
    if (x < ROW_X || x >= ROW_X + ROW_W || y < ROW_Y) return -1;
    int r = (y - ROW_Y) / ROW_STEP, i = first_row(u) + r; return r < ROWS && (y - ROW_Y) % ROW_STEP < ROW_H && i < u->list->count ? i : -1;
}
