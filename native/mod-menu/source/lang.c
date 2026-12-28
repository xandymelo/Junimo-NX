#include "lang.h"
#include <strings.h>
int lang_pt;
void lang_set(const char *code) { lang_pt = !strncasecmp(code, "pt", 2) && (!code[2] || code[2] == '-'); }
