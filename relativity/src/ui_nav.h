#ifndef UI_NAV_H
#define UI_NAV_H

/* UI navigation rules shared by the add-in and its PC state-machine test.
   Pure functions: no gint, no display, no global state.
   origin 0 = blank (editable), 1 = user input (editable),
           2 = computed (NOT editable: typing into it would overwrite the
               computed value as a user input and scramble the table). */

#include "solve.h"

/* Is this row allowed to receive typed input? */
static int ui_editable(const RState *s, int i) {
    return i >= 0 && i < V_N && s->origin[i] != 2;
}

/* Step one editable row away from `from` (never stays), wrapping.
   Used by UP/DOWN and EXE. Returns -1 if nothing else is editable. */
static int ui_step_editable(const RState *s, int from, int delta) {
    for (int step = 1; step <= V_N; step++) {
        int i = (from + delta * step % V_N + V_N) % V_N;
        if (ui_editable(s, i)) return i;
    }
    return -1;
}

#endif
