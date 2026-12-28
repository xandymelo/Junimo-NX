#include "profiles.h"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#define PATH_SIZE 512
static const char *const KEYS[] = { "SMAPI_MODS_PATH", "HOME", "XDG_CONFIG_HOME", "XDG_DATA_HOME" };

static int is_dir(const char *p) { struct stat s; return !stat(p, &s) && S_ISDIR(s.st_mode); }
static int is_file(const char *p) { struct stat s; return !stat(p, &s) && S_ISREG(s.st_mode); }
static char *trim(char *s) { while (*s == ' ' || *s == '\t') s++; char *e = s + strlen(s); while (e > s && strchr(" \t\r\n", e[-1])) *--e = 0; return s; }

static int count_mods(const char *dir, int depth)
{
    DIR *d = opendir(dir); int n = 0; if (!d) return 0;
    for (struct dirent *e; (e = readdir(d));) {
        if (e->d_name[0] == '.') continue;
        char p[PATH_SIZE], m[PATH_SIZE + 16]; if (snprintf(p, sizeof p, "%s/%s", dir, e->d_name) >= (int)sizeof p || !is_dir(p)) continue;
        snprintf(m, sizeof m, "%s/manifest.json", p); n += is_file(m) ? 1 : depth > 0 ? count_mods(p, depth - 1) : 0;
    }
    closedir(d); return n;
}
static int count_dirs(const char *dir)
{
    DIR *d = opendir(dir); int n = 0; if (!d) return 0;
    for (struct dirent *e; (e = readdir(d));) { char p[PATH_SIZE]; if (e->d_name[0] != '.' && snprintf(p, sizeof p, "%s/%s", dir, e->d_name) < (int)sizeof p && is_dir(p)) n++; }
    closedir(d); return n;
}

int profiles_load(const char *base, Profiles *out)
{
    int order[MAX_PROFILES]; char root[PATH_SIZE], p[PATH_SIZE + 96], last[64] = "";
    memset(out, 0, sizeof *out); snprintf(root, sizeof root, "%s/profiles", base);
    DIR *d = opendir(root); if (!d) return 0;
    for (struct dirent *e; out->count < MAX_PROFILES && (e = readdir(d));) {
        if (e->d_name[0] == '.' || strlen(e->d_name) >= sizeof out->items[0].id) continue;
        snprintf(p, sizeof p, "%s/%s/profile.ini", root, e->d_name); FILE *f = fopen(p, "r"); if (!f) continue;
        Profile n = {0}; int o = 1000; char line[320]; strcpy(n.id, e->d_name); strcpy(n.name, e->d_name);
        int fits = snprintf(n.mods, sizeof n.mods, "%s/%s/Mods", root, n.id) < (int)sizeof n.mods && snprintf(n.home, sizeof n.home, "%s/%s/home", root, n.id) < (int)sizeof n.home;
        while (fgets(line, sizeof line, f)) {
            char *k = line, *v; if (!strncmp(k, "\xEF\xBB\xBF", 3)) k += 3;
            k = trim(k); if (*k == '#' || *k == ';' || !(v = strchr(k, '='))) continue;
            *v++ = 0; k = trim(k); v = trim(v); if (!*v) continue;
            if (!strcasecmp(k, "name")) snprintf(n.name, sizeof n.name, "%s", v);
            else if (!strcasecmp(k, "about")) snprintf(n.about, sizeof n.about, "%s", v);
            else if (!strcasecmp(k, "order")) o = atoi(v);
            else if (!strcasecmp(k, "warmup")) n.no_warmup = !strcasecmp(v, "off");
            else if (!strcasecmp(k, "mods")) fits &= snprintf(n.mods, sizeof n.mods, "%s", v) < (int)sizeof n.mods;
            else if (!strcasecmp(k, "home")) fits &= snprintf(n.home, sizeof n.home, "%s", v) < (int)sizeof n.home;
        }
        fclose(f); if (!fits) continue; // a cut path would open the wrong saves
        n.mod_count = count_mods(n.mods, 2); snprintf(p, sizeof p, "%s/.config/StardewValley/Saves", n.home); n.save_count = count_dirs(p);
        int i = out->count++; while (i > 0 && (order[i - 1] > o || (order[i - 1] == o && strcmp(out->items[i - 1].id, n.id) > 0))) { out->items[i] = out->items[i - 1]; order[i] = order[i - 1]; i--; }
        out->items[i] = n; order[i] = o;
    }
    closedir(d);
    snprintf(p, sizeof p, "%s/last.txt", root); FILE *f = fopen(p, "r"); if (f) { if (fgets(last, sizeof last, f)) for (int i = 0; i < out->count; i++) if (!strcmp(out->items[i].id, trim(last))) out->last = i; fclose(f); }
    return out->count;
}

static int make_dirs(const char *path)
{
    char p[PATH_SIZE]; snprintf(p, sizeof p, "%s", path);
    for (char *c = p + 1;; c++) if (*c == '/' || !*c) { char k = *c; *c = 0; if (mkdir(p, 0777) && !is_dir(p)) return -1; if (!k) return 0; *c = k; }
}

// SAMPI-NX skips its background compile when this file exists. Only a file made here is removed.
#define MARK "stardew-perfis"
static int set_warmup(const char *base, int off)
{
    char p[PATH_SIZE], b[32] = ""; snprintf(p, sizeof p, "%s/no-jitwarm", base); FILE *f = fopen(p, "r");
    if (f) { if (!fgets(b, sizeof b, f)) b[0] = 0; fclose(f); return off || strncmp(b, MARK, strlen(MARK)) ? 0 : remove(p); }
    if (!off) return 0;
    if (!(f = fopen(p, "w"))) return -1;
    int bad = fputs(MARK "\n", f) < 0; return fclose(f) || bad ? -1 : 0;
}

int profiles_apply(const char *base, const Profile *p, char *error, size_t error_size)
{
    char path[PATH_SIZE], temp[PATH_SIZE], old[PATH_SIZE], dir[PATH_SIZE], line[512]; FILE *in, *out;
    if (!is_dir(p->mods)) { snprintf(error, error_size, "A pasta de mods não existe: %s", p->mods); return -1; }
    snprintf(dir, sizeof dir, "%s/.config/StardewValley", p->home); int bad = make_dirs(dir); snprintf(dir, sizeof dir, "%s/.local/share", p->home);
    if (bad || make_dirs(dir)) { snprintf(error, error_size, "Não consegui criar a pasta de saves: %s", p->home); return -1; }
    snprintf(path, sizeof path, "%s/mono-options.txt", base); snprintf(temp, sizeof temp, "%s/mono-options.new", base); snprintf(old, sizeof old, "%s/mono-options.old", base);
    // an interrupted change leaves the file under its .old name
    if (!is_file(path) && is_file(old)) rename(old, path);
    if (!(out = fopen(temp, "w"))) { snprintf(error, error_size, "Não consegui gravar no cartão: %s", strerror(errno)); return -1; }
    if ((in = fopen(path, "r"))) {
        while (fgets(line, sizeof line, in)) {
            char *k = trim(line); int ours = !*k; for (size_t i = 0; i < sizeof KEYS / sizeof *KEYS; i++) { size_t n = strlen(KEYS[i]); ours |= !strncmp(k, KEYS[i], n) && k[n] == '='; }
            if (!ours) fprintf(out, "%s\n", k);
        }
        fclose(in);
    }
    fprintf(out, "SMAPI_MODS_PATH=%s\nHOME=%s\nXDG_CONFIG_HOME=%s/.config\nXDG_DATA_HOME=%s/.local/share\n", p->mods, p->home, p->home, p->home);
    bad = ferror(out); bad |= fclose(out);
    // the SD card file system can't rename over an existing file
    if (!bad) { remove(old); int had = is_file(path); bad = had && rename(path, old); if (!bad && rename(temp, path)) { bad = 1; if (had) rename(old, path); } }
    if (bad) { remove(temp); snprintf(error, error_size, "Não consegui gravar a configuração no cartão."); return -1; }
    remove(old);
    if (set_warmup(base, p->no_warmup)) { snprintf(error, error_size, "Não consegui gravar a configuração no cartão."); return -1; }
    snprintf(path, sizeof path, "%s/profiles/last.txt", base); if ((out = fopen(path, "w"))) { fprintf(out, "%s\n", p->id); fclose(out); }
    return 0;
}
