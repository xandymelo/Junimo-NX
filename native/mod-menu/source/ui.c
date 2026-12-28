#include "ui.h"
#include "lang.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <math.h>
#include <stdio.h>
#include <string.h>

#define ROWS 7
#define ROW_X 96
#define ROW_W (UI_W - 2 * ROW_X)
#define PLAY_Y 132
#define PLAY_H 66
#define ROW_Y 218
#define ROW_H 46
#define ROW_STEP 53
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
// the list moves only when the selection would leave it
static int first_row(const Ui *u) { int f = u->selected - 1 - ROWS / 2, last = u->mods->count - ROWS; return f > last ? (last > 0 ? last : 0) : f > 0 ? f : 0; }
static int hint(int x, const char *button, const char *what)
{
    round_rect(x, 652, 34, 34, 17, PAPER, 1); text(x + (34 - text_width(button, 22)) / 2, 677, 22, SKY_TOP, 40, button);
    return text(x + 46, 677, 22, PAPER, 500, what) + 40;
}

void ui_draw(const Ui *u, uint32_t *pixels, int stride)
{
    px = pixels; row_len = stride;
    for (int y = 0; y < UI_H; y++) { uint32_t c = 0xff000000u; float t = (float)y / UI_H; for (int i = 0; i < 3; i++) { int a = (SKY_TOP >> (16 - 8 * i)) & 255, b = (SKY_LOW >> (16 - 8 * i)) & 255; c |= (uint32_t)(a + (b - a) * t) << (8 * i); } for (int x = 0; x < UI_W; x++) px[y * row_len + x] = c; }
    const Mods *m = u->mods; char line[160]; int on = mods_on(m);
    text(ROW_X, 76, 42, PAPER, ROW_W, T("Stardew Valley com mods", "Stardew Valley with mods"));
    snprintf(line, sizeof line, T("%d de %d mods ligados, %d fazenda%s", "%d of %d mods on, %d farm%s"), on, m->count, u->farms, u->farms == 1 ? "" : "s"); text(ROW_X, 112, 21, PAPER_SOFT, ROW_W, line);
    if (!u->selected) round_rect(ROW_X - 5, PLAY_Y - 5, ROW_W + 10, PLAY_H + 10, 21, GOLD, 1);
    round_rect(ROW_X, PLAY_Y, ROW_W, PLAY_H, 16, u->selected ? CARD : CARD_ON, 1);
    text(ROW_X + 28, PLAY_Y + 44, 32, u->selected ? PAPER : INK, 400, T("Jogar", "Play"));
    if (mods_changed(m)) { const char *s = T("Suas mudanças serão salvas", "Your changes will be saved"); text(ROW_X + ROW_W - 28 - text_width(s, 21), PLAY_Y + 41, 21, u->selected ? PAPER_SOFT : INK_SOFT, 500, s); }
    int first = first_row(u);
    for (int r = 0; r < ROWS && first + r < m->count; r++) {
        const Mod *x = &m->items[first + r]; int y = ROW_Y + r * ROW_STEP, here = first + r + 1 == u->selected, fixed = x->kind != FREE, sw = ROW_X + ROW_W - 74;
        if (here) round_rect(ROW_X - 4, y - 4, ROW_W + 8, ROW_H + 8, 16, GOLD, 1);
        round_rect(ROW_X, y, ROW_W, ROW_H, 12, here ? CARD_ON : CARD, 1);
        text(ROW_X + 28, y + 31, 24, here ? INK : x->on ? PAPER : PAPER_SOFT, 350, x->name);
        text(ROW_X + 400, y + 30, 20, here ? INK_SOFT : PAPER_SOFT, 590, x->about);
        round_rect(sw, y + 10, 50, 26, 13, x->on ? LEAF : INK_SOFT, fixed ? .55f : 1); round_rect(sw + (x->on ? 27 : 3), y + 13, 20, 20, 10, PAPER, fixed ? .6f : 1);
    }
    if (m->count > ROWS) {
        int h = ROWS * ROW_STEP - (ROW_STEP - ROW_H), bar = h * ROWS / m->count; round_rect(ROW_X + ROW_W + 18, ROW_Y, 6, h, 3, PAPER, .2f);
        round_rect(ROW_X + ROW_W + 18, ROW_Y + (h - bar) * first / (m->count - ROWS), 6, bar, 3, PAPER, .8f);
    }
    if (!m->count) text(ROW_X, 300, 28, PAPER, ROW_W, T("Nenhum mod encontrado em /switch/smapi-nx/game/Mods", "No mods found in /switch/smapi-nx/game/Mods"));
    if (u->message && *u->message) { round_rect(ROW_X, 596, ROW_W, 40, 12, m->asked >= 0 ? RED : INK, 1); text(ROW_X + 20, 623, 21, PAPER, ROW_W - 40, u->message); }
    int x = hint(ROW_X, "A", !u->selected ? T("Jogar", "Play") : m->items[u->selected - 1].on ? T("Desligar", "Turn off") : T("Ligar", "Turn on")); if (u->selected) x = hint(x, "+", T("Jogar", "Play")); hint(x, "B", mods_changed(m) ? T("Salvar e sair", "Save and exit") : T("Sair", "Exit"));
}
int ui_item_at(const Ui *u, int x, int y)
{
    if (x < ROW_X || x >= ROW_X + ROW_W) return -1;
    if (y >= PLAY_Y && y < PLAY_Y + PLAY_H) return 0;
    if (y < ROW_Y) return -1;
    int r = (y - ROW_Y) / ROW_STEP, i = first_row(u) + r; return r < ROWS && (y - ROW_Y) % ROW_STEP < ROW_H && i < u->mods->count ? i + 1 : -1;
}
