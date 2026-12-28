// usage: preview <font> <mods folder> <out.ppm> <selected> [mods to press, by position...]   Draws the screen on a computer and checks touches.
#include "../source/lang.h"
#include "../source/ui.h"
#include <stdio.h>
#include <stdlib.h>
int main(int c, char **v) { lang_set(getenv("MENU_LANG") ? getenv("MENU_LANG") : "pt-BR"); FILE *f = fopen(v[1], "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); char *b = malloc(n); if (!fread(b, 1, n, f)) return 1; fclose(f);
    static Mods m; static char say[300]; mods_load(v[2], &m); for (int i = 5; i < c; i++) mods_press(&m, atoi(v[i]) - 1, say, sizeof say);
    static uint32_t p[UI_W * UI_H]; Ui u = { &m, 0, 5, say }; if (ui_init(b, n)) return 1;
    int ok = ui_item_at(&u, 600, 160) == 0 && ui_item_at(&u, 600, 230) == 1 && ui_item_at(&u, 600, 268) == -1 && ui_item_at(&u, 600, 285) == 2 && ui_item_at(&u, 600, 600) == -1 && ui_item_at(&u, 10, 230) == -1; u.selected = m.count; ok &= ui_item_at(&u, 600, 545) == m.count;
    printf("%s given the list at the top and at the end, when touching, then the right item answers\n", ok ? "PASS" : "FAIL");
    u.selected = atoi(v[4]); ui_draw(&u, p, UI_W);
    f = fopen(v[3], "wb"); fprintf(f, "P6\n%d %d\n255\n", UI_W, UI_H); for (int i = 0; i < UI_W * UI_H; i++) fwrite(&p[i], 1, 3, f); fclose(f); return !ok; }
