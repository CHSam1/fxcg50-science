#ifndef TABLES_H
#define TABLES_H

/* Constants & formulas reference table (A.5 relativity).
   Only true constants live in the CONSTANTS section; everything else is a
   formula. This is always the LAST menu entry (menu.h M_TABLES), so any new
   tool is inserted before it and it never moves.

   Data is plain C in this header so the add-in and the PC test see the exact
   same strings. No gint dependency here. */
enum { ROW_SECTION = 0, ROW_ENTRY = 1 };

typedef struct { int kind; const char *label; const char *value; } TblRow;

static const TblRow TBL_ROWS[] = {
    { ROW_SECTION, "CONSTANTS", "" },
    { ROW_ENTRY, "c", "2.99792458e8 m/s (exact)" },

    { ROW_SECTION, "FORMULAS - LORENTZ", "" },
    { ROW_ENTRY, "beta", "v / c" },
    { ROW_ENTRY, "gamma", "1 / sqrt(1 - v^2/c^2)" },
    { ROW_ENTRY, "x'", "gamma (x - v t)" },
    { ROW_ENTRY, "t'", "gamma (t - v x / c^2)" },
    { ROW_ENTRY, "x", "gamma (x' + v t')  [inverse]" },
    { ROW_ENTRY, "t", "gamma (t' + v x' / c^2)  [inverse]" },
    { ROW_ENTRY, "u'", "(u - v)/(1 - u v / c^2)" },
    { ROW_ENTRY, "dt", "gamma dt0   (time dilation)" },
    { ROW_ENTRY, "L", "L0 / gamma   (length contraction)" },
    { ROW_ENTRY, "ds^2", "(c dt)^2 - (dx)^2   (invariant)" },
    { ROW_ENTRY, "dt'", "-gamma v dx / c^2   (simultaneity)" },
    { ROW_ENTRY, "tan(theta)", "v / c   (spacetime diagram)" },

    { ROW_SECTION, "FORMULAS - GALILEAN", "" },
    { ROW_ENTRY, "x'", "x - v t" },
    { ROW_ENTRY, "t'", "t" },
    { ROW_ENTRY, "u'", "u - v" },
};
#define TBL_N ((int)(sizeof(TBL_ROWS) / sizeof(TBL_ROWS[0])))

/* Static assertions expressed as compile-time array sizes: test_tables.c
   checks these values so an accidental edit cannot silently break layout. */
#define TBL_CONST_SECTION 0
#define TBL_FIRST_FORMULA 2
#define TBL_GAL_SECTION   15

/* Screen driver: scrolls the table; EXIT returns to the front menu. */
void run_tables_screen(void);

#endif
