// Up and down on a list, once per frame: moves on the press, then repeats while the button is held. No Switch code here.
#pragma once
typedef struct { int way, frames; } Nav;
static inline int nav_step(Nav *n, int up, int down) // -1, 0 or 1
{
    int way = (down != 0) - (up != 0);
    if (way != n->way) { n->way = way; n->frames = 0; return way; }
    return ++n->frames >= 20 && n->frames % 5 == 0 ? way : 0;
}
