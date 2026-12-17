/* Time dilation / length contraction constraint solver.
   dt = gamma*dt0, L = L0/gamma, gamma = 1/sqrt(1-(v/c)^2).
   Pure C with libm only: same object links into add-in and PC tests. */
#include "dilation.h"
#include "solve.h"          /* C_SI */
#include <math.h>

static int finite_num(double x) {
    return (x == x) && (x < 1.0e300) && (x > -1.0e300);
}

void td_clear(TDState *s) {
    for (int i = 0; i < TD_N; i++) { s->v[i] = 0.0; s->origin[i] = 0; }
}

void td_set(TDState *s, int idx, double val, int origin) {
    if (idx < 0 || idx >= TD_N) return;
    if (!finite_num(val)) return;
    s->v[idx] = val;
    s->origin[idx] = (unsigned char)origin;
}

void td_unset(TDState *s, int idx) {
    if (idx < 0 || idx >= TD_N) return;
    s->v[idx] = 0.0;
    s->origin[idx] = 0;
}

int td_known(const TDState *s, int idx) {
    return s->origin[idx] != 0;
}

/* Fill only a still-empty slot; never overwrite a user input. */
static int put(TDState *s, int idx, double val) {
    if (s->origin[idx]) return 0;
    if (!finite_num(val)) return 0;
    s->v[idx] = val;
    s->origin[idx] = 2;                              /* 2 = computed */
    return 1;
}

static double gamma_from_speed(const TDState *s) {
    if (!td_known(s, TD_V)) return 0.0;
    double b = s->v[TD_V] / C_SI;
    if (fabs(b) >= 1.0) return 0.0;                  /* INF or imaginary */
    double q = 1.0 - b * b;
    return (q > 0.0) ? 1.0 / sqrt(q) : 0.0;
}

static double gamma_from_time(const TDState *s) {
    if (!td_known(s, TD_DT0) || !td_known(s, TD_DT)) return 0.0;
    double d0 = s->v[TD_DT0];
    if (d0 <= 0.0) return 0.0;
    double g = s->v[TD_DT] / d0;
    return (g >= 1.0 && finite_num(g)) ? g : 0.0;
}

static double gamma_from_length(const TDState *s) {
    if (!td_known(s, TD_L0) || !td_known(s, TD_L)) return 0.0;
    double l = s->v[TD_L];
    if (l <= 0.0) return 0.0;
    double g = s->v[TD_L0] / l;
    return (g >= 1.0 && finite_num(g)) ? g : 0.0;
}

double td_gamma(const TDState *s) {
    double g = gamma_from_speed(s);
    if (g == 0.0) g = gamma_from_time(s);
    if (g == 0.0) g = gamma_from_length(s);
    return g;
}

int td_inconsistent(const TDState *s) {
    double g[3], n = 0.0;
    g[0] = gamma_from_speed(s);
    g[1] = gamma_from_time(s);
    g[2] = gamma_from_length(s);
    double lo = 0.0, hi = 0.0;
    for (int i = 0; i < 3; i++) {
        if (g[i] <= 0.0) continue;
        if (n == 0.0) { lo = hi = g[i]; }
        else { if (g[i] < lo) lo = g[i]; if (g[i] > hi) hi = g[i]; }
        n++;
    }
    return (n >= 2.0) && (hi - lo > 1.0e-9 * hi);
}

int td_propagate(TDState *s) {
    int total = 0, ch;
    do {
        ch = 0;
        double g = gamma_from_speed(s);
        if (g == 0.0) g = gamma_from_time(s);
        if (g == 0.0) g = gamma_from_length(s);

        if (g > 0.0 && finite_num(g)) {
            if (td_known(s, TD_DT0)) ch += put(s, TD_DT,  g * s->v[TD_DT0]);
            if (td_known(s, TD_DT))  ch += put(s, TD_DT0, s->v[TD_DT] / g);
            if (td_known(s, TD_L0))  ch += put(s, TD_L,   s->v[TD_L0] / g);
            if (td_known(s, TD_L))   ch += put(s, TD_L0,  g * s->v[TD_L]);

            /* gamma fixes only |v|; keep any sign the user already entered. */
            if (!td_known(s, TD_V) && g >= 1.0) {
                double q = 1.0 - 1.0 / (g * g);
                if (q >= 0.0) ch += put(s, TD_V, sqrt(q) * C_SI);
            }
        }
        total += ch;
    } while (ch);
    return total;
}

int td_recompute(TDState *s) {
    double iv[TD_N];
    unsigned char ink[TD_N];
    for (int i = 0; i < TD_N; i++) {
        iv[i]  = s->v[i];
        ink[i] = (s->origin[i] == 1);                /* keep only user inputs */
    }
    for (int i = 0; i < TD_N; i++) { s->v[i] = 0.0; s->origin[i] = 0; }
    for (int i = 0; i < TD_N; i++) if (ink[i]) td_set(s, i, iv[i], 1);
    return td_propagate(s);
}

const char *td_label(int idx) {
    static const char *labels[TD_N] = { "v", "dt0", "dt", "L0", "L" };
    return (idx >= 0 && idx < TD_N) ? labels[idx] : "";
}

const char *td_unit(int idx) {
    if (idx == TD_V) return "m/s";                   /* view shows beta inline */
    if (idx == TD_DT0 || idx == TD_DT) return "s";
    return "m";
}
