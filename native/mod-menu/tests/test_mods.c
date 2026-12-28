#include "../source/lang.h"
#include "../source/mods.h"
#include "../source/nav.h"
#include "../source/setup.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static int failed; static char base[256], say[300];
static void check(int ok, const char *s) { printf("%s %s\n", ok ? "PASS" : "FAIL", s); failed |= !ok; }
static void put(const char *path, const char *text) { char p[700]; snprintf(p, sizeof p, "%s/%s", base, path); for (char *c = p + 1; *c; c++) if (*c == '/') { *c = 0; mkdir(p, 0777); *c = '/'; } FILE *f = fopen(p, "w"); if (!f) exit(3); fputs(text, f); fclose(f); }
static char *get(const char *path) { static char b[4096]; char p[700]; snprintf(p, sizeof p, "%s/%s", base, path); FILE *f = fopen(p, "r"); if (!f) return strcpy(b, "(missing)"); b[fread(b, 1, sizeof b - 1, f)] = 0; fclose(f); return b; }
static int is(const char *path) { char p[700]; struct stat s; snprintf(p, sizeof p, "%s/%s", base, path); return !stat(p, &s); }
static int at(const Mods *m, const char *folder) { for (int i = 0; i < m->count; i++) if (!strcmp(m->items[i].folder, folder)) return i; return -1; }
static int on(const Mods *m, const char *folder) { int i = at(m, folder); return i < 0 ? -1 : m->items[i].on; }
int main(void)
{
    static Mods m; char dir[300]; strcpy(base, "/tmp/modsXXXXXX"); if (!mkdtemp(base)) return 2; snprintf(dir, sizeof dir, "%s/game/Mods", base);
    check(mods_load(dir, &m) == 0, "given no mods folder, when loading, then none is found");
    put("game/Mods/PelipperTown.Mod/manifest.json", "{\n \"Name\": \"Pelipper Town\", \"UniqueID\": \"Griff.PelipperTown\",\n \"Dependencies\": [ { \"UniqueID\": \"spacechase0.SpaceCore\", \"MinimumVersion\": \"1\" }, { \"UniqueID\": \"spacechase0.GenericModConfigMenu\", \"IsRequired\": false }, ] }");
    put("game/Mods/SpaceCore/manifest.json", "{ /* made by \"a tool\" { */ \"Name\": \"SpaceCore\", // note\n \"UniqueID\": \"spacechase0.SpaceCore\" }");
    put("game/Mods/PelipperSwitchCompat/manifest.json", "{ \"Name\": \"Compat\", \"UniqueID\": \"stardewnx.PelipperSwitchCompat\", \"Dependencies\": [ { \"UniqueID\": \"Griff.PelipperTown\", \"IsRequired\": false } ] }");
    put("game/Mods/.MoreGrass/manifest.json", "\xEF\xBB\xBF{ \"name\": \"More Grass\", \"uniqueid\": \"epicbellyflop45.moregrass\", \"Extra\": { \"Name\": \"wrong\", \"list\": [1, true, null, \"x\"] } }");
    put("game/Mods/.[MG] Flowers/manifest.json", "{ \"Name\": \"Flores \\u00e9 \\\"x\\\"\", \"UniqueID\": \"A.Flowers\", \"ContentPackFor\": { \"UniqueID\": \"EpicBellyFlop45.MoreGrass\" } }");
    put("game/Mods/.CustomCompanions/manifest.json", "{ \"Name\": \"Custom Companions\", \"UniqueID\": \"PeacefulEnd.CustomCompanions\" }");
    put("game/Mods/.Wild Animals/[CC] a/manifest.json", "{ \"Name\": \"Wild Animals\", \"UniqueID\": \"W.CC\", \"ContentPackFor\": { \"UniqueID\": \"PeacefulEnd.CustomCompanions\" } }");
    put("game/Mods/.Wild Animals/[CP] a/manifest.json", "{ \"Name\": \"Wild Animals CP\", \"UniqueID\": \"W.CP\", \"ContentPackFor\": { \"UniqueID\": \"Pathoschild.ContentPatcher\" }, \"Dependencies\": [ { \"UniqueID\": \"W.CC\" } ] }");
    put("game/Mods/.NeedsMissing/manifest.json", "{ \"Name\": \"Orphan\", \"UniqueID\": \"X.Orphan\", \"Dependencies\": [ { \"UniqueID\": \"Not.Here\" } ] }");
    put("game/Mods/.ContentPatcher/manifest.json", "{ \"Name\": \"Content Patcher\", \"UniqueID\": \"Pathoschild.ContentPatcher\" }");
    put("game/Mods/Broken/manifest.json", "{ \"Name\": \"Bro"); put("game/Mods/notes/readme.txt", "x"); put("game/Mods/PelipperTown.Mod/assets/a.txt", "keep");
    int n = mods_load(dir, &m), g = at(&m, "[MG] Flowers");
    check(n == 10 && at(&m, "Broken") >= 0 && !strcmp(m.items[at(&m, "Broken")].name, "Broken"), "given folders with and without a manifest, when loading, then each mod is listed once and a broken one keeps its folder name");
    check(on(&m, "SpaceCore") == 1 && on(&m, "MoreGrass") == 0 && mods_on(&m) == 4, "given folders with a dot, when loading, then those are off");
    check(g >= 0 && !strcmp(m.items[g].name, "Flores \xC3\xA9 \"x\"") && !strcmp(m.items[at(&m, "MoreGrass")].name, "More Grass"), "given comments, escapes and other letter case, when loading, then the names are right");
    check(m.count > 0 && at(&m, "PelipperTown.Mod") == 0, "given all mods, when loading, then Pokemon comes first");
    mods_press(&m, g, say, sizeof say); check(on(&m, "[MG] Flowers") == 1 && on(&m, "MoreGrass") == 1 && strstr(say, "More Grass"), "given a pack that is off, when switching it on, then the mod it needs goes on and is named");
    mods_press(&m, at(&m, "MoreGrass"), say, sizeof say); check(on(&m, "[MG] Flowers") == 0 && on(&m, "MoreGrass") == 0 && strstr(say, "Flores"), "given a mod others need, when switching it off, then those go off and are named");
    mods_press(&m, at(&m, "Wild Animals"), say, sizeof say); check(on(&m, "Wild Animals") == 1 && on(&m, "CustomCompanions") == 1 && on(&m, "ContentPatcher") == 1, "given a folder with two packs, when switching it on, then what both need goes on");
    mods_press(&m, at(&m, "NeedsMissing"), say, sizeof say); check(on(&m, "NeedsMissing") == 0 && strstr(say, "Not.Here"), "given a mod whose dependency is not installed, when switching it on, then it stays off and says why");
    mods_press(&m, at(&m, "PelipperSwitchCompat"), say, sizeof say); check(on(&m, "PelipperSwitchCompat") == 1 && *say, "given the Switch fixes, when pressing, then they stay on");
    mods_press(&m, at(&m, "SpaceCore"), say, sizeof say); check(on(&m, "SpaceCore") == 1 && *say, "given a library in use, when pressing, then it stays on");
    int p = at(&m, "PelipperTown.Mod");
    mods_press(&m, p, say, sizeof say); check(on(&m, "PelipperTown.Mod") == 1 && *say, "given Pokemon is on, when pressing once, then it only asks");
    mods_press(&m, at(&m, "MoreGrass"), say, sizeof say); mods_press(&m, p, say, sizeof say); check(on(&m, "PelipperTown.Mod") == 1, "given it asked and another mod was pressed, when pressing Pokemon again, then it asks again");
    mods_press(&m, p, say, sizeof say); check(on(&m, "PelipperTown.Mod") == 0 && on(&m, "SpaceCore") == 0, "given it asked, when pressing again, then Pokemon and its library go off");
    check(is("game/Mods/PelipperTown.Mod") && mods_changed(&m), "given changes on the screen, when not saved, then no folder changed");
    check(!mods_save(&m, say, sizeof say) && is("game/Mods/.PelipperTown.Mod/assets/a.txt") && !is("game/Mods/PelipperTown.Mod") && is("game/Mods/.SpaceCore") && is("game/Mods/MoreGrass") && is("game/Mods/Wild Animals/[CC] a/manifest.json") && !mods_changed(&m), "given changes, when saving, then only the dot changes and files stay");
    static Mods again; mods_load(dir, &again); check(again.count == n && mods_on(&again) == mods_on(&m) && !mods_has(&again, "SPACECHASE0.SpaceCore") && mods_has(&again, "pathoschild.contentpatcher"), "given it was saved, when loading again, then the choice is the same");
    mods_press(&again, at(&again, "PelipperTown.Mod"), say, sizeof say); check(on(&again, "PelipperTown.Mod") == 1 && on(&again, "SpaceCore") == 1, "given Pokemon is off, when pressing once, then it goes on with its library");
    mods_press(&again, at(&again, "ContentPatcher"), say, sizeof say); put("game/Mods/SpaceCore/x.txt", "in the way");
    check(mods_save(&again, say, sizeof say) == -1 && *say && is("game/Mods/.PelipperTown.Mod") && !is("game/Mods/PelipperTown.Mod") && is("game/Mods/ContentPatcher") && is("game/Mods/SpaceCore/x.txt"), "given a folder in the way, when saving, then every folder is as before and there is a message");
    put("mono-options.txt", "--interp=-tiering\nHOME=/switch/smapi-nx/profiles/outros/home\nSMAPI_MODS_PATH=/old/Mods\nMONO_LOG_LEVEL=debug"); put("home/.config/StardewValley/Saves/farm_1/farm_1", "x");
    char want[600]; snprintf(want, sizeof want, "SMAPI_MODS_PATH=%s/game/Mods\nHOME=%s/home\n", base, base);
    int r = setup_apply(base, 0, say, sizeof say); char *o = get("mono-options.txt");
    check(!r && strstr(o, want) && !strstr(o, "outros") && !strstr(o, "/old") && strstr(o, "--interp=-tiering\n") && strstr(o, "MONO_LOG_LEVEL=debug\n"), "given the old profile options, when starting, then the game uses its own mods and saves and other options stay");
    check(is("no-jitwarm"), "given no warm-up, when starting, then the game is told to skip it");
    r = setup_apply(base, 1, say, sizeof say); check(!r && !is("no-jitwarm"), "given the warm-up is wanted, when starting, then it is on again");
    put("no-jitwarm", ""); r = setup_apply(base, 1, say, sizeof say); check(!r && is("no-jitwarm"), "given the user turned the warm-up off by hand, when starting, then their file stays");
    check(setup_farms(base) == 1 && !strcmp(get("home/.config/StardewValley/Saves/farm_1/farm_1"), "x"), "given all of this, when finished, then the farms are untouched and counted");
    Nav nav = {0}; int first = nav_step(&nav, 0, 1), rest = 0; for (int i = 0; i < 30; i++) rest += nav_step(&nav, 0, 0);
    check(first == 1 && !rest, "given the list, when down is tapped for one frame, then it moves exactly one row");
    int again1 = nav_step(&nav, 0, 1); nav_step(&nav, 0, 0); int again2 = nav_step(&nav, 0, 1); nav_step(&nav, 0, 0); check(again1 == 1 && again2 == 1 && nav_step(&nav, 1, 0) == -1, "given quick taps, when pressing down twice and then up, then each tap moves");
    nav_step(&nav, 0, 0); int normal = 0; for (int i = 0; i < 12; i++) normal += nav_step(&nav, 0, 1); nav_step(&nav, 0, 0); check(normal == 1, "given a normal press of a fifth of a second, when released, then it moves only one row");
    int held = 0; for (int i = 0; i < 60; i++) held += nav_step(&nav, 0, 1); check(held > 5 && held < 12, "given down is held for a second, when waiting, then it keeps moving at a readable speed");
    check(nav_step(&nav, 1, 0) == -1 && nav_step(&nav, 1, 1) == 0, "given down is held, when changing to up, then it moves up at once, and both together do nothing");
    lang_set("pt-BR"); int br = lang_pt; lang_set("pt"); int pt = lang_pt; lang_set("en-US"); int en = lang_pt; lang_set("ja"); int ja = lang_pt; lang_set(""); int none = lang_pt;
    check(br && pt && !en && !ja && !none, "given the console language, when it is Portuguese, then the menu is Portuguese, and English for any other");
    put("game/Mods/SpaceCore/manifest.json", "{ \"Name\": \"SpaceCore\", \"UniqueID\": \"spacechase0.SpaceCore\" }");
    static Mods e, q; lang_set("en-US"); mods_load(dir, &e); lang_set("pt-BR"); mods_load(dir, &q); int same = e.count != q.count, known = 0;
    for (int i = 0; i < e.count && i < q.count; i++) if (*e.items[i].about) { known++; same |= !strcmp(e.items[i].about, q.items[i].about) || strcmp(e.items[i].folder, q.items[i].folder); }
    check(!same && known >= 5, "given both languages, when loading, then the same mods come with a description in each language");
    lang_set("en-US"); mods_load(dir, &e); mods_press(&e, at(&e, "NeedsMissing"), say, sizeof say); check(!strcmp(say, "Orphan needs Not.Here, which is not installed."), "given English, when a dependency is missing, then the message is English");
    int w = at(&e, "PelipperTown.Mod"); if (!e.items[w].on) { e.items[at(&e, "SpaceCore")].on = 1; e.items[w].on = 1; } mods_press(&e, w, say, sizeof say); check(strstr(say, "Press again") && e.items[w].on, "given English, when switching Pokemon off, then the question is English");
    setup_apply("/nowhere", 0, say, sizeof say); check(!strncmp(say, "The mods folder", 15), "given English, when the mods folder is missing, then the error is English");
    return failed;
}
