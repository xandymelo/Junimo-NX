// Profiles for SAMPI-NX: each one has its own mods folder and home (saves, config, logs). No Switch code here, so it is tested on a computer.
#pragma once
#include <stddef.h>
#define MAX_PROFILES 16
typedef struct { char id[64], name[64], about[160], mods[96], home[96]; int mod_count, save_count, no_warmup; } Profile;
typedef struct { Profile items[MAX_PROFILES]; int count, last; } Profiles;
// base: the SAMPI-NX folder. Reads <base>/profiles/<id>/profile.ini (name, about, order, mods, home, warmup=off). Returns the number found.
int profiles_load(const char *base, Profiles *out);
// Points the game to the profile in <base>/mono-options.txt, keeping every other line. Returns 0, or -1 with a message and nothing changed.
int profiles_apply(const char *base, const Profile *p, char *error, size_t error_size);
