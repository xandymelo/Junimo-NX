#include "setup.h"
#include "lang.h"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define PATH_SIZE 512
static const char *const KEYS[] = { "SMAPI_MODS_PATH", "HOME", "XDG_CONFIG_HOME", "XDG_DATA_HOME" };
static int is_dir(const char *p) { struct stat s; return !stat(p, &s) && S_ISDIR(s.st_mode); }
static int is_file(const char *p) { struct stat s; return !stat(p, &s) && S_ISREG(s.st_mode); }
static char *trim(char *s) { while (*s == ' ' || *s == '\t') s++; char *e = s + strlen(s); while (e > s && strchr(" \t\r\n", e[-1])) *--e = 0; return s; }


static int count_dirs(const char *dir)
{
    DIR *d = opendir(dir); int n = 0; if (!d) return 0;
    for (struct dirent *e; (e = readdir(d));) { char p[PATH_SIZE]; if (e->d_name[0] != '.' && snprintf(p, sizeof p, "%s/%s", dir, e->d_name) < (int)sizeof p && is_dir(p)) n++; }
    closedir(d); return n;
}

int setup_farms(const char *base) { char p[PATH_SIZE]; return snprintf(p, sizeof p, "%s/home/.config/StardewValley/Saves", base) < (int)sizeof p ? count_dirs(p) : 0; }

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

int setup_apply(const char *base, int warmup, char *error, size_t error_size)
{
    char mods[PATH_SIZE], home[PATH_SIZE]; snprintf(mods, sizeof mods, "%s/game/Mods", base); snprintf(home, sizeof home, "%s/home", base);
    char path[PATH_SIZE], temp[PATH_SIZE], old[PATH_SIZE], dir[PATH_SIZE + 32], line[512]; FILE *in, *out;
    if (!is_dir(mods)) { snprintf(error, error_size, T("A pasta de mods não existe: %s", "The mods folder does not exist: %s"), mods); return -1; }
    snprintf(dir, sizeof dir, "%s/.config/StardewValley", home); int bad = make_dirs(dir); snprintf(dir, sizeof dir, "%s/.local/share", home);
    if (bad || make_dirs(dir)) { snprintf(error, error_size, T("Não consegui criar a pasta de saves: %s", "Could not create the saves folder: %s"), home); return -1; }
    snprintf(path, sizeof path, "%s/mono-options.txt", base); snprintf(temp, sizeof temp, "%s/mono-options.new", base); snprintf(old, sizeof old, "%s/mono-options.old", base);
    // an interrupted change leaves the file under its .old name
    if (!is_file(path) && is_file(old)) rename(old, path);
    if (!(out = fopen(temp, "w"))) { snprintf(error, error_size, T("Não consegui gravar no cartão: %s", "Could not write to the SD card: %s"), strerror(errno)); return -1; }
    if ((in = fopen(path, "r"))) {
        while (fgets(line, sizeof line, in)) {
            char *k = trim(line); int ours = !*k; for (size_t i = 0; i < sizeof KEYS / sizeof *KEYS; i++) { size_t n = strlen(KEYS[i]); ours |= !strncmp(k, KEYS[i], n) && k[n] == '='; }
            if (!ours) fprintf(out, "%s\n", k);
        }
        fclose(in);
    }
    fprintf(out, "SMAPI_MODS_PATH=%s\nHOME=%s\nXDG_CONFIG_HOME=%s/.config\nXDG_DATA_HOME=%s/.local/share\n", mods, home, home, home);
    bad = ferror(out); bad |= fclose(out);
    // the SD card file system can't rename over an existing file
    if (!bad) { remove(old); int had = is_file(path); bad = had && rename(path, old); if (!bad && rename(temp, path)) { bad = 1; if (had) rename(old, path); } }
    if (bad) { remove(temp); snprintf(error, error_size, T("Não consegui gravar a configuração no cartão.", "Could not write the settings to the SD card.")); return -1; }
    remove(old);
    if (set_warmup(base, !warmup)) { snprintf(error, error_size, T("Não consegui gravar a configuração no cartão.", "Could not write the settings to the SD card.")); return -1; }
    return 0;
}
