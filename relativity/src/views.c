/* Adapter layer: wraps concrete solvers into the generic SolverView used
   by the shared screen driver, and computes each info line.
   No gint dependency: links into both PC tests and the add-in. */
#include "solver.h"
#include <stdio.h>
#include <math.h>

/* ---------- Lorentz adapters ---------- */
static void lv_clear(void *p)                        { rs_clear((RState *)p); }
static void lv_set(void *p, int i, double x, int o)  { rs_set((RState *)p, i, x, o); }
static void lv_unset(void *p, int i)                 { rs_unset((RState *)p, i); }
static int  lv_known(const void *p, int i)           { return rs_known((const RState *)p, i); }
static int  lv_origin(const void *p, int i)          { return ((const RState *)p)->origin[i]; }
static double lv_value(const void *p, int i)         { return ((const RState *)p)->v[i]; }
static int  lv_recompute(void *p)                    { return rs_recompute((RState *)p); }
static const char *lv_label(int i)                   { return rs_label(i); }
static const char *lv_unit(int i)                    { return rs_unit(i); }

/* gamma plus the invariant interval. In normal mode ds is the single-event
   interval; in delta mode the same state means two-event coordinate
   differences, so ds is the spacetime interval between the events and we
   add a simultaneity verdict (Δt=0 / Δt'=0). */
static void lv_info(const SolverView *v, char *out, int cap) {
    const RState *s = (const RState *)v->st;
    double g = rs_gamma(s);
    double ct, ds2 = 0.0;
    int have_event = 0;

    if (rs_known(s, V_X) && rs_known(s, V_T)) {
        ct = C_SI * s->v[V_T];
        ds2 = ct * ct - s->v[V_X] * s->v[V_X];
        have_event = 1;
    } else if (rs_known(s, V_XP) && rs_known(s, V_TP)) {
        ct = C_SI * s->v[V_TP];
        ds2 = ct * ct - s->v[V_XP] * s->v[V_XP];
        have_event = 1;
    }

    char gpart[32], dpart[40], spart[28];
    if (g > 0.0 && g < 1.0e300)
        snprintf(gpart, sizeof(gpart), "gamma %.4f", g);
    else
        snprintf(gpart, sizeof(gpart), "gamma INF");

    if (!have_event) {
        snprintf(dpart, sizeof(dpart), "ds ---");
    } else if (ds2 > 0.0) {
        snprintf(dpart, sizeof(dpart), "ds %.4g m", sqrt(ds2));
    } else if (ds2 < 0.0) {
        snprintf(dpart, sizeof(dpart), "ds %.4g i m", sqrt(-ds2));
    } else {
        snprintf(dpart, sizeof(dpart), "ds 0 (light)");
    }

    if (v->delta_mode) {
        int st = rs_known(s, V_T)  && fabs(s->v[V_T])  < 1.0e-12;
        int stp = rs_known(s, V_TP) && fabs(s->v[V_TP]) < 1.0e-12;
        if (st && stp)      snprintf(spart, sizeof(spart), "SIM both");
        else if (st)        snprintf(spart, sizeof(spart), "SIM in S");
        else if (stp)       snprintf(spart, sizeof(spart), "SIM in S'");
        else                snprintf(spart, sizeof(spart), "no SIM");
        snprintf(out, cap, "%s   %s   %s", gpart, dpart, spart);
    } else {
        snprintf(out, cap, "%s   %s", gpart, dpart);
    }
}

void lorentz_view(SolverView *v, RState *st) {
    v->title = "Lorentz Solver";
    v->badge = "SR";
    v->n = V_N;
    v->speed_first = V_V;
    v->speed_last  = V_UP;
    v->speed_in_c = 1;              /* beta input, c shown inline */
    v->delta_mode = 0;
    v->delta_ok = 1;                /* F3 toggles delta mode here */
    v->st = st;
    v->clear = lv_clear; v->set = lv_set; v->unset = lv_unset;
    v->known = lv_known; v->origin = lv_origin; v->value = lv_value;
    v->recompute = lv_recompute; v->label = lv_label; v->unit = lv_unit;
    v->info = lv_info;
}

/* ---------- Galilean adapters ---------- */
static void gv_clear(void *p)                        { gs_clear((GState *)p); }
static void gv_set(void *p, int i, double x, int o)  { gs_set((GState *)p, i, x, o); }
static void gv_unset(void *p, int i)                 { gs_unset((GState *)p, i); }
static int  gv_known(const void *p, int i)           { return gs_known((const GState *)p, i); }
static int  gv_origin(const void *p, int i)          { return ((const GState *)p)->origin[i]; }
static double gv_value(const void *p, int i)         { return ((const GState *)p)->v[i]; }
static int  gv_recompute(void *p)                    { return gs_recompute((GState *)p); }
static const char *gv_label(int i)                   { return gs_label(i); }
static const char *gv_unit(int i)                    { return gs_unit(i); }

static void gv_info(const SolverView *v, char *out, int cap) {
    (void)v;
    snprintf(out, cap, "Galilean: t'=t, SI m/s, no c limit");
}

void galileo_view(SolverView *v, GState *st) {
    v->title = "Galileo Solver";
    v->badge = "GAL";
    v->n = G_N;
    v->speed_first = G_V;
    v->speed_last  = G_UP;
    v->speed_in_c = 0;              /* SI m/s input, "m/s" in Unit column */
    v->delta_mode = 0;
    v->delta_ok = 0;
    v->st = st;
    v->clear = gv_clear; v->set = gv_set; v->unset = gv_unset;
    v->known = gv_known; v->origin = gv_origin; v->value = gv_value;
    v->recompute = gv_recompute; v->label = gv_label; v->unit = gv_unit;
    v->info = gv_info;
}

/* ---------- Dilation adapters ---------- */
static void tdv_clear(void *p)                        { td_clear((TDState *)p); }
static void tdv_set(void *p, int i, double x, int o)  { td_set((TDState *)p, i, x, o); }
static void tdv_unset(void *p, int i)                 { td_unset((TDState *)p, i); }
static int  tdv_known(const void *p, int i)           { return td_known((const TDState *)p, i); }
static int  tdv_origin(const void *p, int i)          { return ((const TDState *)p)->origin[i]; }
static double tdv_value(const void *p, int i)         { return ((const TDState *)p)->v[i]; }
static int  tdv_recompute(void *p)                    { return td_recompute((TDState *)p); }
static const char *tdv_label(int i)                   { return td_label(i); }
static const char *tdv_unit(int i)                    { return td_unit(i); }

static void tdv_info(const SolverView *v, char *out, int cap) {
    const TDState *s = (const TDState *)v->st;
    double g = td_gamma(s);
    if (g > 0.0) {
        if (td_inconsistent(s))
            snprintf(out, cap, "gamma %.4f   CHECK: inputs disagree", g);
        else
            snprintf(out, cap, "gamma %.4f   dt=g*dt0   L=L0/g", g);
    } else if (td_known(s, TD_V) &&
               fabs(fabs(s->v[TD_V]) - C_SI) < 1.0e-6) {
        snprintf(out, cap, "gamma INF   |v|=c: no finite dilation");
    } else {
        snprintf(out, cap, "gamma ---   need |v|<c or dt/dt0 or L0/L");
    }
}

void dilation_view(SolverView *v, TDState *st) {
    v->title = "Dilation Solver";
    v->badge = "TD/LC";
    v->n = TD_N;
    v->speed_first = TD_V;
    v->speed_last  = TD_V;          /* only v is a speed here */
    v->speed_in_c = 1;              /* beta input, c shown inline */
    v->delta_mode = 0;
    v->delta_ok = 0;
    v->st = st;
    v->clear = tdv_clear; v->set = tdv_set; v->unset = tdv_unset;
    v->known = tdv_known; v->origin = tdv_origin; v->value = tdv_value;
    v->recompute = tdv_recompute; v->label = tdv_label; v->unit = tdv_unit;
    v->info = tdv_info;
}

/* ---------- shared unit policy (pure, testable on PC) ---------- */
int sv_uses_beta(const SolverView *v, int i) {
    return v->speed_in_c && i >= v->speed_first && i <= v->speed_last;
}

double sv_display_value(const SolverView *v, int i, double si) {
    return sv_uses_beta(v, i) ? si / C_SI : si;
}

const char *sv_display_unit(const SolverView *v, int i) {
    if (sv_uses_beta(v, i)) return "c";
    return v->unit(i);                 /* m, s or m/s (Galilean speeds) */
}

double sv_input_value(const SolverView *v, int i, double entered) {
    return sv_uses_beta(v, i) ? entered * C_SI : entered;
}

/* Display label: Δ prefix on coordinate rows in delta_mode (not on v/u/u',
   which keep their meaning as relative speeds). */
void sv_label(const SolverView *v, int i, char *buf, int cap) {
    const char *base = v->label(i);
    if (v->delta_mode && v->delta_ok && i < v->speed_first)
        snprintf(buf, cap, "d%s", base);     /* dx, dx', dt, dt' */
    else
        snprintf(buf, cap, "%s", base);
}

/* ---------- shared navigation ---------- */
int sv_editable(const SolverView *v, int i) {
    return i >= 0 && i < v->n && v->origin(v->st, i) != 2;
}

int sv_step(const SolverView *v, int from, int delta) {
    /* A runtime `% v->n` emits ___sdivsi3_i4i, which this SH-elf link does
       not provide. Field counts are tiny (5 or 7): wrap by comparison. */
    int n = v->n;
    int dir = (delta < 0) ? -1 : 1;
    for (int step = 1; step <= n; step++) {
        int i = from + dir * step;
        while (i >= n) i -= n;
        while (i < 0) i += n;
        if (sv_editable(v, i)) return i;
    }
    return -1;
}
