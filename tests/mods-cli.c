// usage: mods-cli <smapi-nx folder> [folder to press...]   Does what the start screen does, on a computer.
#include "../seletor/source/mods.h"
#include "../seletor/source/setup.h"
#include <stdio.h>
#include <string.h>
int main(int c, char **v) { static Mods m; char p[600], say[300] = ""; snprintf(p, sizeof p, "%s/game/Mods", v[1]); mods_load(p, &m);
  for (int a = 2; a < c; a++) for (int i = 0; i < m.count; i++) if (!strcmp(m.items[i].folder, v[a])) { mods_press(&m, i, say, sizeof say); if (m.asked == i) mods_press(&m, i, say, sizeof say); if (*say) printf("  %s\n", say); break; }
  int r = mods_save(&m, say, sizeof say) || setup_apply(v[1], mods_has(&m, "spacechase0.SpaceCore"), say, sizeof say); printf("%d mods on%s%s\n", mods_on(&m), r ? ", ERROR " : "", r ? say : ""); return r; }
