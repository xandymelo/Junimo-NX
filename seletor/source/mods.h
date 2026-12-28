// The mods of the game folder: which are on, what they need, and switching them (a folder that starts with a dot is off for SMAPI). No Switch code here.
#pragma once
#include <stddef.h>
#define MAX_MODS 64
enum { FREE, ALWAYS_ON, FOLLOWS }; // FOLLOWS: a library, on only while a mod that is on needs it
typedef struct { char folder[128], name[80]; const char *about, *warning; char ids[4][80], needs[8][80]; int id_count, need_count, kind, order, on, was_on; } Mod;
typedef struct { char dir[256]; Mod items[MAX_MODS]; int count, asked; } Mods;
int mods_load(const char *dir, Mods *m);                       // number of mods found
void mods_press(Mods *m, int i, char *say, size_t size);        // switches mod i with what it needs; the first press only asks when farms may lose something
int mods_save(Mods *m, char *say, size_t size);                 // renames the folders. 0, or -1 with everything as before
int mods_on(const Mods *m); int mods_changed(const Mods *m); int mods_has(const Mods *m, const char *id); // has: found and on
