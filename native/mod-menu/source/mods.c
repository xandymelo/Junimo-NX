#include "mods.h"
#include "lang.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#define PATH_SIZE 768

// What this app knows about some mods. Others work too: they are listed after these, by name. Texts: Portuguese, English.
static const struct { const char *id, *about[2], *warning[2]; int kind; } KNOWN[] = {
    { "Griff.PelipperTown", { "Pokémon para capturar, treinar e levar junto", "Pokémon to catch, train and take along" }, { "Seus Pokémon ficam guardados e voltam quando você religar. Aperte de novo para desligar.", "Your Pokémon are kept and come back when you turn this on again. Press again to turn it off." }, FREE },
    { "shekurika.WaterFish", { "Mostra na água os peixes que dá para pescar", "Shows the fish you can catch in the water" }, { 0, 0 }, FREE },
    { "Annosz.UiInfoSuite2", { "Experiência, sorte do dia e dicas nos itens", "Experience, daily luck and item tips" }, { 0, 0 }, FREE },
    { "Pathoschild.LookupAnything", { "Informações sobre o que você apontar", "Information about whatever you point at" }, { 0, 0 }, FREE },
    { "thimadera.RealClock", { "Relógio que anda de minuto em minuto", "A clock that moves minute by minute" }, { 0, 0 }, FREE },
    { "berkayylmao.InfiniteZoom", { "Mais níveis de zoom", "More zoom levels" }, { 0, 0 }, FREE },
    { "PeacefulEnd.DynamicReflections", { "Reflexos na água", "Reflections in the water" }, { 0, 0 }, FREE },
    { "EpicBellyFlop45.MoreGrass", { "Permite novos tipos de grama", "Allows new kinds of grass" }, { 0, 0 }, FREE },
    { "Alvadea.MoreGrassPack", { "Grama com flores e montinhos de neve", "Grass with flowers and small piles of snow" }, { 0, 0 }, FREE },
    { "jorgamun.HorseSqueeze", { "O cavalo passa em lugares apertados", "Your horse fits through narrow places" }, { 0, 0 }, FREE },
    { "PeacefulEnd.CustomCompanions", { "Permite animais novos; a memória crescia com ele", "Allows new animals; memory use kept growing with it" }, { 0, 0 }, FREE },
    { "SmolHooman.WildAnimals", { "Animais silvestres; a memória crescia com ele", "Wild animals; memory use kept growing with it" }, { 0, 0 }, FREE },
    { "Pathoschild.ContentPatcher", { "Base para pacotes que mudam o jogo", "Needed by packs that change the game" }, { 0, 0 }, FREE },
    { "DIGUS.MailFrameworkMod", { "Base para mods que mandam cartas", "Needed by mods that send letters" }, { 0, 0 }, FREE },
    { "spacechase0.GenericModConfigMenu", { "Menu para configurar os mods dentro do jogo", "A menu to set up mods inside the game" }, { 0, 0 }, FREE },
    { "spacechase0.SpaceCore", { "Liga e desliga junto com os mods que precisam dele", "Goes on and off with the mods that need it" }, { 0, 0 }, FOLLOWS },
    { "stardewnx.PelipperSwitchCompat", { "Ajustes para o Switch, sempre ligados", "Fixes for the Switch, always on" }, { 0, 0 }, ALWAYS_ON },
};
#define KNOWN_COUNT ((int)(sizeof KNOWN / sizeof *KNOWN))

static int is_dir(const char *p) { struct stat s; return !stat(p, &s) && S_ISDIR(s.st_mode); }
static int exists(const char *p) { struct stat s; return !stat(p, &s); }

// ---- manifest.json: JSON with comments and trailing commas, keys in any letter case ----
typedef struct { const char *p; char name[80], id[80], pack_for[80], needs[8][80]; int need_count, bad; } Manifest;
static void space(Manifest *m)
{
    for (;;) {
        while (*m->p && strchr(" \t\r\n,", *m->p)) m->p++;
        if (m->p[0] == '/' && m->p[1] == '/') m->p += strcspn(m->p, "\n");
        else if (m->p[0] == '/' && m->p[1] == '*') { const char *e = strstr(m->p + 2, "*/"); m->p = e ? e + 2 : m->p + strlen(m->p); }
        else return;
    }
}
static void string(Manifest *m, char *out, size_t size)
{
    size_t n = 0; char quote = *m->p++;
    while (*m->p && *m->p != quote) {
        char c[4]; int len = 1; c[0] = *m->p++;
        if (c[0] == '\\' && *m->p) {
            char e = *m->p++; c[0] = e == 'n' || e == 't' || e == 'r' ? ' ' : e;
            if (e == 'u') {
                unsigned u = 0; int i = 0; for (; i < 4 && *m->p; i++) { char h[2] = { *m->p++, 0 }; u = u * 16 + (unsigned)strtoul(h, 0, 16); }
                if (u < 0x80) c[0] = (char)(u ? u : ' ');
                else if (u < 0x800) { c[0] = (char)(0xc0 | u >> 6); c[1] = (char)(0x80 | (u & 63)); len = 2; }
                else { c[0] = (char)(0xe0 | u >> 12); c[1] = (char)(0x80 | (u >> 6 & 63)); c[2] = (char)(0x80 | (u & 63)); len = 3; }
            }
        }
        if (n + (size_t)len < size) { memcpy(out + n, c, (size_t)len); n += (size_t)len; }
    }
    out[n] = 0; if (*m->p) m->p++; else m->bad = 1;
}
enum { TOP, PACK, LIST, NEED, OTHER };
static void value(Manifest *m, int where, int depth)
{
    space(m);
    if (depth > 32 || !*m->p) { m->bad = 1; return; }
    if (*m->p == '"' || *m->p == '\'') { char skip[8]; string(m, skip, sizeof skip); return; }
    if (*m->p == '[') {
        m->p++;
        for (space(m); !m->bad && *m->p != ']'; space(m)) { if (!*m->p) { m->bad = 1; return; } value(m, where == LIST && *m->p == '{' ? NEED : OTHER, depth + 1); }
        if (!m->bad) m->p++;
        return;
    }
    if (*m->p != '{') { size_t n = strcspn(m->p, ",]} \t\r\n/"); if (!n) m->bad = 1; m->p += n; return; }
    char need[80] = ""; int required = 1; m->p++;
    for (space(m); !m->bad && *m->p != '}'; space(m)) {
        char key[40], *to = 0; if (*m->p != '"' && *m->p != '\'') { m->bad = 1; return; }
        string(m, key, sizeof key); space(m); if (*m->p != ':') { m->bad = 1; return; }
        m->p++; space(m);
        int id = !strcasecmp(key, "UniqueID");
        if (where == TOP) to = id ? m->id : !strcasecmp(key, "Name") ? m->name : 0; else if (where == PACK && id) to = m->pack_for; else if (where == NEED && id) to = need;
        if (where == NEED && !strcasecmp(key, "IsRequired")) required = strncasecmp(m->p + (*m->p == '"'), "false", 5) != 0;
        if (to && *m->p == '"') string(m, to, 80);
        else value(m, where == TOP && !strcasecmp(key, "ContentPackFor") ? PACK : where == TOP && !strcasecmp(key, "Dependencies") ? LIST : OTHER, depth + 1);
    }
    if (m->bad) return;
    m->p++; if (where == NEED && required && *need && m->need_count < 8) strcpy(m->needs[m->need_count++], need);
}

static int has_id(const Mod *x, const char *id) { for (int i = 0; i < x->id_count; i++) if (!strcasecmp(x->ids[i], id)) return 1; return 0; }
static void need(Mod *x, const char *id) { for (int i = 0; i < x->need_count; i++) if (!strcasecmp(x->needs[i], id)) return; if (*id && x->need_count < 8) strcpy(x->needs[x->need_count++], id); }
static void read_manifest(const char *path, Mod *x)
{
    FILE *f = fopen(path, "rb"); if (!f) return;
    char *b = malloc(65536); size_t n = b ? fread(b, 1, 65535, f) : 0; fclose(f); if (!b) return;
    b[n] = 0; static Manifest m; memset(&m, 0, sizeof m); m.p = b + (strncmp(b, "\xEF\xBB\xBF", 3) ? 0 : 3); value(&m, TOP, 0); free(b);
    if (m.bad || !*m.id) return;
    if (!x->id_count && *m.name) strcpy(x->name, m.name);
    if (x->id_count < 4) strcpy(x->ids[x->id_count++], m.id);
    need(x, m.pack_for); for (int i = 0; i < m.need_count; i++) need(x, m.needs[i]);
}
// a folder can hold several mods (a group); SMAPI looks inside until it finds a manifest
static int read_folder(const char *dir, Mod *x, int depth)
{
    char p[PATH_SIZE]; int found = 0; if (snprintf(p, sizeof p, "%s/manifest.json", dir) >= (int)sizeof p) return 0;
    if (exists(p)) { read_manifest(p, x); return 1; }
    DIR *d = depth ? opendir(dir) : 0; if (!d) return 0;
    for (struct dirent *e; (e = readdir(d));) if (e->d_name[0] != '.' && snprintf(p, sizeof p, "%s/%s", dir, e->d_name) < (int)sizeof p && is_dir(p)) found |= read_folder(p, x, depth - 1);
    closedir(d); return found;
}

static int before(const Mod *a, const Mod *b) { int n = strcasecmp(a->name, b->name); return a->order != b->order ? a->order < b->order : n ? n < 0 : strcmp(a->folder, b->folder) < 0; }
int mods_load(const char *dir, Mods *m)
{
    memset(m, 0, sizeof *m); m->asked = -1; snprintf(m->dir, sizeof m->dir, "%s", dir);
    DIR *d = opendir(dir); if (!d) return 0;
    for (struct dirent *e; m->count < MAX_MODS && (e = readdir(d));) {
        int off = e->d_name[0] == '.'; const char *name = e->d_name + off; char p[PATH_SIZE];
        if (!*name || *name == '.' || strlen(name) >= sizeof m->items[0].folder || snprintf(p, sizeof p, "%s/%s", dir, e->d_name) >= (int)sizeof p || !is_dir(p)) continue;
        static Mod x; memset(&x, 0, sizeof x); strcpy(x.folder, name); snprintf(x.name, sizeof x.name, "%s", name);
        if (!read_folder(p, &x, 2)) continue;
        if (off) { char other[PATH_SIZE]; snprintf(other, sizeof other, "%s/%s", dir, name); if (exists(other)) continue; } // an old copy next to the one in use
        for (int i = 0; i < x.need_count;) if (has_id(&x, x.needs[i])) { memmove(x.needs[i], x.needs[i + 1], (size_t)(7 - i) * sizeof x.needs[0]); x.need_count--; } else i++;
        x.on = x.was_on = !off; x.order = KNOWN_COUNT; x.about = "";
        for (int k = 0; k < KNOWN_COUNT; k++) if (has_id(&x, KNOWN[k].id)) { x.order = k; x.about = KNOWN[k].about[!lang_pt]; x.warning = KNOWN[k].warning[!lang_pt]; x.kind = KNOWN[k].kind; break; }
        int i = m->count++; while (i > 0 && before(&x, &m->items[i - 1])) { m->items[i] = m->items[i - 1]; i--; }
        m->items[i] = x;
    }
    closedir(d); return m->count;
}

static int find(const Mods *m, const char *id) { for (int i = 0; i < m->count; i++) if (has_id(&m->items[i], id)) return i; return -1; }
static int needs(const Mods *m, int a, int b) { for (int k = 0; k < m->items[a].need_count; k++) if (has_id(&m->items[b], m->items[a].needs[k])) return 1; return 0; }
static void add(char *list, size_t size, const char *name) { size_t n = strlen(list); snprintf(list + n, size - n, "%s%s", n ? ", " : "", name); }
static const char *missing(const Mods *m, int i, int depth)
{
    for (int k = 0; k < m->items[i].need_count; k++) { int n = find(m, m->items[i].needs[k]); if (n < 0) return m->items[i].needs[k]; const char *deep = depth ? missing(m, n, depth - 1) : 0; if (deep) return deep; }
    return 0;
}
static void turn_on(Mods *m, int i, char *also, size_t size)
{
    m->items[i].on = 1;
    for (int k = 0; k < m->items[i].need_count; k++) { int n = find(m, m->items[i].needs[k]); if (n >= 0 && !m->items[n].on) { add(also, size, m->items[n].name); turn_on(m, n, also, size); } }
}
static void turn_off(Mods *m, int i, char *also, size_t size)
{
    m->items[i].on = 0;
    for (int n = 0; n < m->count; n++) if (m->items[n].on && m->items[n].kind != ALWAYS_ON && needs(m, n, i)) { add(also, size, m->items[n].name); turn_off(m, n, also, size); }
}
static int wanted(const Mods *m, int i) { for (int n = 0; n < m->count; n++) if (m->items[n].on && needs(m, n, i)) return 1; return 0; }

void mods_press(Mods *m, int i, char *say, size_t size)
{
    *say = 0; int asked = m->asked; m->asked = -1; if (i < 0 || i >= m->count) return;
    Mod *x = &m->items[i]; char also[200] = "";
    if (x->kind == ALWAYS_ON && x->on) { snprintf(say, size, T("%s corrige o jogo no Switch e fica sempre ligado.", "%s fixes the game on the Switch and stays on."), x->name); return; }
    if (x->kind == FOLLOWS) { snprintf(say, size, T("%s liga e desliga sozinho, junto com os mods que precisam dele.", "%s goes on and off by itself, with the mods that need it."), x->name); return; }
    if (!x->on) {
        const char *id = missing(m, i, 8); if (id) { snprintf(say, size, T("%s precisa de %s, que não está instalado.", "%s needs %s, which is not installed."), x->name, id); return; }
        turn_on(m, i, also, sizeof also); if (*also) snprintf(say, size, T("Também liguei: %s", "Also turned on: %s"), also);
        return;
    }
    // what goes off with it can have a warning too
    static Mods after; after = *m; turn_off(&after, i, also, sizeof also); const char *warning = 0;
    for (int n = 0; n < m->count && !warning; n++) if (m->items[n].on && !after.items[n].on) warning = m->items[n].warning;
    if (warning && asked != i) { m->asked = i; snprintf(say, size, "%s", warning); return; }
    *m = after; if (*also) snprintf(say, size, T("Também desliguei: %s", "Also turned off: %s"), also);
    for (int n = 0; n < m->count; n++) if (m->items[n].kind == FOLLOWS && m->items[n].on && !wanted(m, n)) m->items[n].on = 0;
}

static int move(const Mods *m, const Mod *x, int on)
{
    char from[PATH_SIZE], to[PATH_SIZE]; snprintf(from, sizeof from, "%s/%s%s", m->dir, on ? "." : "", x->folder); snprintf(to, sizeof to, "%s/%s%s", m->dir, on ? "" : ".", x->folder);
    return exists(to) ? -1 : rename(from, to);
}
int mods_save(Mods *m, char *say, size_t size)
{
    for (int i = 0; i < m->count; i++) {
        Mod *x = &m->items[i]; if (x->on == x->was_on || !move(m, x, x->on)) continue;
        int stuck = 0; while (i-- > 0) if (m->items[i].on != m->items[i].was_on) stuck |= move(m, &m->items[i], m->items[i].was_on);
        snprintf(say, size, stuck ? T("Erro no cartão ao mudar %s. Confira a pasta de mods.", "SD card error while changing %s. Check the mods folder.") : T("Não consegui mudar %s no cartão. Nada foi alterado.", "Could not change %s on the SD card. Nothing was changed."), x->name); return -1;
    }
    for (int i = 0; i < m->count; i++) m->items[i].was_on = m->items[i].on;
    return 0;
}
int mods_on(const Mods *m) { int n = 0; for (int i = 0; i < m->count; i++) n += m->items[i].on; return n; }
int mods_changed(const Mods *m) { for (int i = 0; i < m->count; i++) if (m->items[i].on != m->items[i].was_on) return 1; return 0; }
int mods_has(const Mods *m, const char *id) { int i = find(m, id); return i >= 0 && m->items[i].on; }
