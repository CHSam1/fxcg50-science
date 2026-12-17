/* Relativity toolkit: Physics.g3a-style front menu with four tools.
   1 Lorentz  2 Galileo  3 Dilation  4 Constants (last).
   Lorentz has an F3 toggle for Δ-quantity labels (two-event intervals).
   Each tool returns to this menu on EXIT; EXIT here quits the add-in. */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <fxlibc/printf.h>
#include <stdio.h>
#include "menu.h"
#include "solver.h"
#include "tables.h"

static void draw_menu(int sel) {
    dclear(C_WHITE);
    drect(0, 0, 383, 19, C_DARK);
    dtext(6, 3, C_WHITE, "Relativity");
    dtext(340, 3, C_LIGHT, "MENU");
    dtext(8, 24, C_DARK, "Choose a tool:");

    for (int i = 0; i < M_N; i++) {
        int y = 40 + i * 37;   /* 4 entries must clear the footer at y=190 */
        int on = (i == sel);
        drect(6, y - 3, 377, y + 33, on ? C_LIGHT : C_WHITE);
        drect_border(6, y - 3, 377, y + 33, C_WHITE, 1, on ? C_RED : C_DARK);
        char line[48];
        snprintf(line, sizeof(line), "%d  %s", i + 1, menu_label(i));
        dtext(14, y, on ? C_RED : C_BLACK, line);
        dtext(14, y + 14, C_DARK, menu_hint(i));
    }

    drect(0, 190, 383, 191, C_DARK);
    dtext(6, 195, C_DARK, "1-4 or UP/DN+EXE = open   EXIT = quit");
    dupdate();
}

static void launch(int index) {
    if (index == M_LORENTZ) {
        RState st;
        SolverView v;
        lorentz_view(&v, &st);
        v.clear(v.st);
        run_solver_screen(&v);
    } else if (index == M_GALILEO) {
        GState st;
        SolverView v;
        galileo_view(&v, &st);
        v.clear(v.st);
        run_solver_screen(&v);
    } else if (index == M_DILATION) {
        TDState st;
        SolverView v;
        dilation_view(&v, &st);
        v.clear(v.st);
        run_solver_screen(&v);
    } else if (index == M_TABLES) {
        run_tables_screen();
    }
}

int main(void) {
    __printf_enable_fp();   /* fxlibc disables %f/%g by default */
    int sel = M_FIRST;

    /* CG50 digit keys are a matrix; map with explicit table (same as screens). */
    static const int codes[10] = {
        KEY_0, KEY_1, KEY_2, KEY_3, KEY_4,
        KEY_5, KEY_6, KEY_7, KEY_8, KEY_9
    };

    while (1) {
        draw_menu(sel);
        int k = getkey().key;

        int digit = -1;
        for (int d = 0; d < 10; d++) if (k == codes[d]) { digit = d; break; }
        if (digit >= 0) {
            int idx = menu_digit(digit);
            if (idx >= 0) launch(idx);
            continue;
        }

        switch (k) {
            case KEY_UP:   sel = menu_step(sel, -1); break;
            case KEY_DOWN: sel = menu_step(sel,  1); break;
            case KEY_EXE:  launch(sel); break;
            case KEY_EXIT: return 1;
            default: break;
        }
    }
}
