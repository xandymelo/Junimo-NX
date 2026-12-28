#pragma once
// Texts are written in place in both languages: T("português", "English"). Call lang_set before loading the mods.
extern int lang_pt;
void lang_set(const char *code); // the console language, like "pt-BR": Portuguese, or English for any other
#define T(pt, en) (lang_pt ? pt : en)
