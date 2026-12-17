/* Shared Physics.g3a-style table screen: one input box, live re-solve,
   computed rows read-only. Driven through SolverView so the same code runs
   the Lorentz and Galilean solvers. Key handling identical to the previous
   single-solver add-in. */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <fxlibc/printf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "solver.h"

/* CG50 digit keys are a matrix, not contiguous. Explicit table. */
static int key_digit(int key) {
    static const int codes[10] = {
        KEY_0, KEY_1, KEY_2, KEY_3, KEY_4,
        KEY_5, KEY_6, KEY_7, KEY_8, KEY_9
    };
    for (int d = 0; d < 10; d++) if (key == codes[d]) return d;
    return -1;
}

static void edit_num(char *buf, int cap, int key) {
    int n = (int)strlen(buf);
    if (key == KEY_DEL) {
        if (n > 0) buf[n - 1] = 0;
        return;
    }
    if (n >= cap - 1) return;
    int d = key_digit(key);
    if (d >= 0) {
        buf[n] = (char)('0' + d); buf[n + 1] = 0;
    } else if (key == KEY_DOT) {
        if (strchr(buf, '.') == NULL) { buf[n] = '.'; buf[n + 1] = 0; }
    } else if (key == KEY_EXP) {
        if (strchr(buf, 'e') == NULL) { buf[n] = 'e'; buf[n + 1] = 0; }
    } else if (key == KEY_NEG || key == KEY_MINUS) {
        char *e = strchr(buf, 'e');
        if (e == NULL) { if (n == 0) { buf[0] = '-'; buf[1] = 0; } }
        else if (e[1] == 0) { buf[n] = '-'; buf[n + 1] = 0; }
    }
}

static int is_typing_key(int key) {
    if (key_digit(key) >= 0) return 1;
    return key == KEY_DOT || key == KEY_EXP || key == KEY_NEG || key == KEY_MINUS;
}

static void fmt_num(char *out, int cap, double val) {
    double a = fabs(val);
    if (a == 0.0) { snprintf(out, cap, "0"); return; }
    if (a >= 1.0e6 || a < 1.0e-3) snprintf(out, cap, "%.4g", val);
    else snprintf(out, cap, "%.7g", val);
}

static void fmt_sci(char *out, int cap, double x) {
    char t[32], mant[24];
    char *e;
    int expo;
    snprintf(t, sizeof(t), "%.4g", x);
    e = strchr(t, 'e');
    if (e && (e[1] == '+' || e[1] == '-') && e[2] == '0') {
        *e = 0; strcpy(mant, t); expo = atoi(e + 1);
        snprintf(out, cap, "%se%d", mant, expo);
    } else {
        snprintf(out, cap, "%s", t);
    }
}

#define ROW_Y(i)  (36 + (i) * 18)
#define LBL_X     8
#define VAL_X     52
#define UNIT_X    288
#define INBOX_Y   175

/* Speed/unit policy lives in views.c as sv_uses_beta / sv_display_value /
   sv_display_unit so the same rules can be regression-tested on PC. */

static void draw(SolverView *v, int sel, const char *msg,
                 int editing, const char *buf) {
    dclear(C_WHITE);
    drect(0, 0, 383, 19, C_DARK);
    dtext(6, 3, C_WHITE, v->title);
    dtext(340, 3, C_LIGHT, v->badge);

    dtext(LBL_X, 21, C_DARK, "Name");
    dtext(VAL_X, 21, C_DARK, "Value");
    dtext(UNIT_X, 21, C_DARK, "Unit");
    if (v->delta_mode) dtext(150, 3, C_LIGHT, "DELTA");

    for (int i = 0; i < v->n; i++) {
        int y = ROW_Y(i);
        int computed = (v->origin(v->st, i) == 2);
        int fg  = (i == sel) ? (computed ? C_BLUE : C_RED) : C_BLACK;
        int box = (i == sel) ? C_LIGHT : C_WHITE;
        drect(3, y - 2, 380, y + 14, box);
        drect_border(3, y - 2, 380, y + 14, C_WHITE, 1, fg);
        {
            char lbl[16];
            sv_label(v, i, lbl, (int)sizeof(lbl));
            dtext(LBL_X, y, fg, lbl);
        }

        if (v->known(v->st, i)) {
            char tmp[48];
            if (sv_uses_beta(v, i)) {
                char beta[24], ms[24];
                fmt_num(beta, (int)sizeof(beta), sv_display_value(v, i, v->value(v->st, i)));
                fmt_sci(ms, (int)sizeof(ms), v->value(v->st, i));
                snprintf(tmp, sizeof(tmp), "%s c = %s m/s", beta, ms);
            } else {
                /* Galilean speeds are already SI m/s: no c conversion. */
                fmt_num(tmp, (int)sizeof(tmp), v->value(v->st, i));
            }
            dtext(VAL_X, y, computed ? C_BLUE : C_BLACK, tmp);
            if (computed) dtext(252, y, C_BLUE, "calc");
        } else {
            dtext(VAL_X, y, C_DARK, "- - - - - -");
        }
        if (!sv_uses_beta(v, i)) dtext(UNIT_X, y, C_DARK, sv_display_unit(v, i));
    }

    int info_y = 160;
    drect(0, info_y, 383, info_y + 1, C_DARK);
    char line[96];
    v->info(v, line, (int)sizeof(line));
    dtext(6, info_y + 3, C_BLACK, line);

    {
        char ibuf[56];
        int editable = sv_editable(v, sel);
        drect(3, INBOX_Y - 2, 380, INBOX_Y + 14, C_WHITE);
        drect_border(3, INBOX_Y - 2, 380, INBOX_Y + 14, C_WHITE, 1,
                     editing ? C_RED : (editable ? C_DARK : C_BLUE));
        {
            char lbl[16];
            sv_label(v, sel, lbl, (int)sizeof(lbl));
            if (editing) {
                snprintf(ibuf, sizeof(ibuf), "%s = %s_", lbl, buf);
                dtext(8, INBOX_Y, C_RED, ibuf);
            } else if (!editable) {
                snprintf(ibuf, sizeof(ibuf), "%s = computed (read-only)", lbl);
                dtext(8, INBOX_Y, C_BLUE, ibuf);
            } else {
                snprintf(ibuf, sizeof(ibuf), "%s = %s   (type to edit)",
                         lbl, v->known(v->st, sel) ? "input" : "blank");
                dtext(8, INBOX_Y, C_DARK, ibuf);
            }
        }
    }
    if (msg && msg[0]) dtext(6, 192, C_RED, msg);
    else dtext(6, 192, C_DARK, "Blank = unknown; fill any subset.");
    if (v->delta_ok)
        dtext(4, 205, C_DARK, "TYPE EXE/UP/DN=next AC=del F1=row F2=all F3=delta EXIT=menu");
    else
        dtext(4, 205, C_DARK, "TYPE EXE/UP/DN=next AC=del F1=row F2=all EXIT=menu");

    dupdate();
}

static int confirm_box(const char *title, const char *question) {
    drect(30, 78, 353, 150, C_WHITE);
    drect_border(30, 78, 353, 150, C_WHITE, 2, C_RED);
    drect(30, 78, 353, 98, C_DARK);
    dtext(38, 82, C_WHITE, title);
    dtext(38, 108, C_BLACK, question);
    dtext(38, 132, C_DARK, "EXE = Yes    EXIT = No");
    dupdate();
    while (1) {
        int k = getkey().key;
        if (k == KEY_EXE) return 1;
        if (k == KEY_EXIT || k == KEY_DEL) return 0;
    }
}

static int commit_buf(const SolverView *v, int sel, const char *buf) {
    if (buf[0] == 0) {
        v->unset(v->st, sel);
    } else {
        double val = sv_input_value(v, sel, atof(buf));  /* beta only for Lorentz */
        v->set(v->st, sel, val, 1);
    }
    return v->recompute(v->st);
}

static void move_row(const SolverView *v, char *buf, int cap, int *sel, int delta,
                     char *msg, int mcap) {
    int n = commit_buf(v, *sel, buf);
    int next = sv_step(v, *sel, delta);
    if (next >= 0) {
        *sel = next;
        if (v->origin(v->st, *sel) == 1)
            fmt_num(buf, cap, sv_display_value(v, *sel, v->value(v->st, *sel)));
        else buf[0] = 0;
        snprintf(msg, mcap, "Row %s; %d solved", v->label(*sel), n);
    } else {
        buf[0] = 0;
        snprintf(msg, mcap, "%d solved; no editable row", n);
    }
}

static void do_del_row(const SolverView *v, int sel, char *msg, int cap) {
    char q[72];
    snprintf(q, sizeof(q), "Clear field '%s' ?", v->label(sel));
    if (confirm_box("Delete row", q)) {
        v->unset(v->st, sel);
        v->recompute(v->st);
        snprintf(msg, cap, "Field cleared; recomputed");
    } else {
        snprintf(msg, cap, "Delete cancelled");
    }
}

static void do_del_all(const SolverView *v, char *msg, int cap) {
    if (confirm_box("Delete all", "Clear ALL fields ?")) {
        v->clear(v->st);
        snprintf(msg, cap, "All cleared");
    } else {
        snprintf(msg, cap, "Delete cancelled");
    }
}

void run_solver_screen(SolverView *v) {
    int sel = 0, editing = 0;
    char buf[32]; buf[0] = 0;
    char msg[72]; msg[0] = 0;

    while (1) {
        draw(v, sel, msg, editing, buf);
        int k = getkey().key;

        if (k == KEY_F3 && v->delta_ok) {
            v->delta_mode = !v->delta_mode;   /* toggle Δ label mode */
            snprintf(msg, sizeof(msg), v->delta_mode ?
                     "DELTA mode: dx,dx',dt,dt'" : "Normal mode");
            continue;
        }

        if (editing) {
            if (k == KEY_UP || k == KEY_DOWN) {
                move_row(v, buf, (int)sizeof(buf), &sel, k == KEY_UP ? -1 : 1,
                         msg, (int)sizeof(msg));
            } else if (k == KEY_EXE) {
                move_row(v, buf, (int)sizeof(buf), &sel, 1, msg, (int)sizeof(msg));
            } else if (k == KEY_EXIT) {
                int n = commit_buf(v, sel, buf);
                snprintf(msg, sizeof(msg), "Saved; %d solved", n);
                editing = 0;
            } else if (k == KEY_ACON) {
                editing = 0;
                v->unset(v->st, sel);
                v->recompute(v->st);
                snprintf(msg, sizeof(msg), "Field %s cleared", v->label(sel));
            } else if (k == KEY_F1) {
                editing = 0;
                do_del_row(v, sel, msg, (int)sizeof(msg));
            } else if (k == KEY_F2) {
                editing = 0;
                do_del_all(v, msg, (int)sizeof(msg));
            } else {
                edit_num(buf, (int)sizeof(buf), k);
                int n = commit_buf(v, sel, buf);
                snprintf(msg, sizeof(msg), "%d solved", n);
            }
            continue;
        }

        if (is_typing_key(k)) {
            if (!sv_editable(v, sel)) {
                snprintf(msg, sizeof(msg), "Row %s is computed; not editable", v->label(sel));
                continue;
            }
            editing = 1;
            buf[0] = 0;
            edit_num(buf, (int)sizeof(buf), k);
            int n = commit_buf(v, sel, buf);
            snprintf(msg, sizeof(msg), "%d solved", n);
            continue;
        }

        switch (k) {
            case KEY_UP:
            case KEY_DOWN: {
                int next = sv_step(v, sel, k == KEY_UP ? -1 : 1);
                if (next >= 0) sel = next;
                msg[0] = 0;
                break;
            }
            case KEY_EXE: {
                int next = sv_step(v, sel, 1);
                if (next >= 0) sel = next;
                editing = 1;
                if (v->origin(v->st, sel) == 1)
                    fmt_num(buf, (int)sizeof(buf), sv_display_value(v, sel, v->value(v->st, sel)));
                else buf[0] = 0;
                msg[0] = 0;
                break;
            }
            case KEY_ACON:
                v->unset(v->st, sel);
                v->recompute(v->st);
                snprintf(msg, sizeof(msg), "Field %s cleared", v->label(sel));
                break;
            case KEY_F1:
                do_del_row(v, sel, msg, (int)sizeof(msg));
                break;
            case KEY_F2:
                do_del_all(v, msg, (int)sizeof(msg));
                break;
            case KEY_EXIT:
                return;                 /* back to front menu */
            default:
                break;
        }
    }
}
