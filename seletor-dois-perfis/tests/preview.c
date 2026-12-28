// usage: preview <font> <out.ppm> <selected> [message]   Draws the screen on a computer and checks touches.
#include "../source/ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) { FILE *f = fopen(v[1], "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); char *b = malloc(n); if (!fread(b, 1, n, f)) return 1; fclose(f);
    static Profiles l = { .items = { { "pokemon", "Pokémon", "Pelipper Town, peixes visíveis e dicas na tela", "", "", 7, 5 }, { "outros", "Sem Pokémon", "Visual novo, animais silvestres, zoom, relógio e dicas na tela, com um texto comprido demais", "", "", 13, 3 }, { "x", "Terceiro", "teste", "", "", 1, 1 }, { "y", "Quarto", "teste", "", "", 1, 1 } }, .count = 2 };
    if (c > 5) l.count = atoi(v[5]);
    static uint32_t p[UI_W * UI_H]; Ui u = { &l, atoi(v[3]), c > 4 && *v[4] ? v[4] : NULL }; if (ui_init(b, n)) return 1; ui_draw(&u, p, UI_W);
    if (l.count == 2) printf("%s given two rows, when touching them and the gap, then the right one answers\n", ui_row_at(&u, 600, 240) == 0 && ui_row_at(&u, 600, 390) == 1 && ui_row_at(&u, 600, 320) == -1 && ui_row_at(&u, 600, 540) == -1 && ui_row_at(&u, 10, 240) == -1 ? "PASS" : "FAIL");
    f = fopen(v[2], "wb"); fprintf(f, "P6\n%d %d\n255\n", UI_W, UI_H); for (int i = 0; i < UI_W * UI_H; i++) fwrite(&p[i], 1, 3, f); fclose(f); return 0; }
