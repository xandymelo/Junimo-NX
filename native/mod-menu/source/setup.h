// Start options of SAMPI-NX. No Switch code here.
#pragma once
#include <stddef.h>
// Points the game to its own mods and saves in <base>/mono-options.txt, keeping every other line, and turns the background compile on or off.
// Returns 0, or -1 with a message and the options as before.
int setup_apply(const char *base, int warmup, char *error, size_t size);
int setup_farms(const char *base);
