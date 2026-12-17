/* Scrollable constants & formulas screen. */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <stdio.h>
#include "tables.h"

#define VIEW_ROWS 12
#define TOP_Y     32

static void draw_table(int first) {
    dclear(C_WHITE);
    drect(0, 0, 383, 19, C_DARK);
    dtext(6, 3, C_WHITE, "Constants & Formulas");
    dtext(330, 3, C_LIGHT, "REF");
    dtext(6, 21, C_DARK, "A.5 Relativity  -  c and all formulas");

    for (int r = 0; r < VIEW_ROWS; r++) {
        int idx = first + r;
        if (idx >= TBL_N) break;
        int y = TOP_Y + r * 13;
        const TblRow *row = &TBL_ROWS[idx];
        if (row->kind == ROW_SECTION) {
            drect(2, y - 1, 381, y + 11, C_LIGHT);
            dtext(6, y, C_DARK, row->label);
        } else {
            dtext(10, y, C_BLACK, row->label);
            dtext(96, y, C_BLUE, row->value);
        }
    }

    drect(0, 195, 383, 196, C_DARK);
    char foot[80];
    int last = first + VIEW_ROWS;
    if (last > TBL_N) last = TBL_N;
    snprintf(foot, sizeof(foot), "UP/DN scroll  %d-%d of %d   EXIT=menu",
             first + 1, last, TBL_N);
    dtext(6, 199, C_DARK, foot);
    dupdate();
}

void run_tables_screen(void) {
    int first = 0;
    int max_first = TBL_N - VIEW_ROWS;
    if (max_first < 0) max_first = 0;
    while (1) {
        draw_table(first);
        int k = getkey().key;
        if (k == KEY_DOWN) {
            if (first < max_first) first++;
        } else if (k == KEY_UP) {
            if (first > 0) first--;
        } else if (k == KEY_EXIT) {
            return;
        }
    }
}
