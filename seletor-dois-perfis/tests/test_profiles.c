#include "../source/profiles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static int failed; static char base[256];
static void check(int ok, const char *s) { printf("%s %s\n", ok ? "PASS" : "FAIL", s); failed |= !ok; }
static void put(const char *path, const char *text) { char p[600]; snprintf(p, sizeof p, "%s/%s", base, path); for (char *c = p + 1; *c; c++) if (*c == '/') { *c = 0; mkdir(p, 0777); *c = '/'; } FILE *f = fopen(p, "w"); fputs(text, f); fclose(f); }
static char *get(const char *path) { static char b[4096]; char p[600]; snprintf(p, sizeof p, "%s/%s", base, path); FILE *f = fopen(p, "r"); if (!f) return strcpy(b, "(missing)"); b[fread(b, 1, sizeof b - 1, f)] = 0; fclose(f); return b; }
static int isdir(const char *p) { struct stat s; return !stat(p, &s) && S_ISDIR(s.st_mode); }
int main(void) {
    static Profiles l; char err[200] = "", want[600], line[400]; strcpy(base, "/tmp/perfXXXXXX"); if (!mkdtemp(base)) return 2;
    check(profiles_load(base, &l) == 0, "given no profiles folder, when loading, then none is found");
    char ini[600]; snprintf(ini, sizeof ini, "\xEF\xBB\xBFname = Pokémon\r\nabout=Pelipper Town\r\norder=1\r\nmods=%s/game/Mods\r\nhome=%s/home\r\n", base, base); put("profiles/pokemon/profile.ini", ini);
    put("profiles/outros/profile.ini", "# comment\nname=Sem Pokémon\norder=2\n"); put("profiles/outros/Mods/A/manifest.json", "{}"); put("profiles/outros/Mods/B/C/manifest.json", "{}"); put("profiles/outros/Mods/.Off/manifest.json", "{}");
    put("profiles/broken/readme.txt", "x"); put("game/Mods/X/manifest.json", "{}"); put("home/.config/StardewValley/Saves/farm_1/farm_1", "x");
    int n = profiles_load(base, &l);
    check(n == 2 && !strcmp(l.items[0].name, "Pokémon") && !strcmp(l.items[1].name, "Sem Pokémon"), "given two profiles and a folder without profile.ini, when loading, then the two come in order");
    snprintf(want, sizeof want, "%s/profiles/outros/Mods", base);
    check(n == 2 && !strcmp(l.items[1].mods, want), "given a profile without paths, when loading, then it uses its own folders");
    check(n == 2 && l.items[1].mod_count == 2 && l.items[0].mod_count == 1 && l.items[0].save_count == 1, "given mods and saves, when loading, then active mods and farms are counted");
    put("mono-options.txt", "--interp=-tiering\nHOME=/old\nMONO_LOG_LEVEL=debug\nSMAPI_MODS_PATH=/old/Mods");
    int r = n == 2 ? profiles_apply(base, &l.items[1], err, sizeof err) : -1; char *o = get("mono-options.txt"); snprintf(line, sizeof line, "SMAPI_MODS_PATH=%s/profiles/outros/Mods\n", base);
    check(!r && strstr(o, line) && !strstr(o, "/old"), "given another profile was active, when choosing one, then the game uses the new mods and saves");
    check(!r && strstr(o, "--interp=-tiering\n") && strstr(o, "MONO_LOG_LEVEL=debug\n"), "given other options in the file, when choosing a profile, then they are kept");
    snprintf(want, sizeof want, "%s/profiles/outros/home/.config/StardewValley", base); check(isdir(want), "given a new profile, when choosing it, then its save folder is created");
    profiles_load(base, &l); check(l.last == 1, "given a profile was chosen, when loading again, then it is the selected one");
    char before[4096]; strcpy(before, get("mono-options.txt")); Profile bad = l.items[1]; strcpy(bad.mods, "/nowhere/Mods"); err[0] = 0;
    check(profiles_apply(base, &bad, err, sizeof err) == -1 && err[0] && !strcmp(before, get("mono-options.txt")), "given a missing mods folder, when choosing it, then there is a message and nothing changes");
    check(!strcmp(get("home/.config/StardewValley/Saves/farm_1/farm_1"), "x"), "given all of this, when finished, then existing saves are untouched");
    put("profiles/outros/profile.ini", "name=Sem\norder=2\nwarmup=off\n"); profiles_load(base, &l);
    r = profiles_apply(base, &l.items[1], err, sizeof err); check(!r && strcmp(get("no-jitwarm"), "(missing)"), "given a profile with warmup=off, when choosing it, then the game skips the background warm-up");
    r = profiles_apply(base, &l.items[0], err, sizeof err); check(!r && !strcmp(get("no-jitwarm"), "(missing)"), "given the next profile wants the warm-up, when choosing it, then it is on again");
    put("no-jitwarm", ""); r = profiles_apply(base, &l.items[0], err, sizeof err); check(!r && !*get("no-jitwarm"), "given the user turned the warm-up off by hand, when choosing a profile, then their file stays");
    return failed; }
