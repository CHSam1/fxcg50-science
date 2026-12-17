#ifndef MENU_H
#define MENU_H

/* Front-menu navigation shared by the add-in and its PC test.
   Functions are pure: no gint, no display, no global state.
   Constants & Formulas is always the LAST entry, by design: new tools
   are inserted before it so it stays at the bottom. */
enum { M_FIRST = 0, M_LORENTZ = 0, M_GALILEO = 1,
       M_DILATION = 2, M_TABLES = 3, M_N = 4 };

/* Full label for each entry (index 0..M_N-1). */
static const char *menu_label(int i) {
    static const char *labels[M_N] = {
        "Lorentz Solver",
        "Galileo Solver",
        "Time Dilation / Length Contr.",
        "Constants & Formulas"
    };
    return (i >= 0 && i < M_N) ? labels[i] : "";
}

/* One-line hint shown under each entry. */
static const char *menu_hint(int i) {
    static const char *hints[M_N] = {
        "7-field SR transform & velocity addition",
        "7-field Galilean transform & velocity sum",
        "dt = gamma*dt0, L = L0/gamma",
        "c, Lorentz / Galilean formulas (reference)"
    };
    return (i >= 0 && i < M_N) ? hints[i] : "";
}

/* Move selection by delta with wraparound. */
static int menu_step(int from, int delta) {
    return (from + delta % M_N + M_N) % M_N;
}

/* Digit key 1..4 -> entry index; anything else -> -1. */
static int menu_digit(int d) {
    return (d >= 1 && d <= M_N) ? d - 1 : -1;
}

#endif
