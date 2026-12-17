/* Pure constraint solver for special relativity (SI units).
   x,x' in metres; t,t' in seconds; v,u,u' in m/s.
   No platform headers: same file used by add-in and PC regression test. */
#include "solve.h"
#include <math.h>

static int finite_num(double x) {
    return (x == x) && (x < 1.0e300) && (x > -1.0e300);
}

void rs_clear(RState *s) {
    for (int i = 0; i < V_N; i++) { s->v[i] = 0.0; s->origin[i] = 0; }
}

void rs_set(RState *s, int idx, double val, int origin) {
    if (idx < 0 || idx >= V_N) return;
    if (!finite_num(val)) return;
    /* No speed ceiling: any finite value is accepted. Formulas decide
       what is computable (sqrt of a negative simply yields blank). */
    s->v[idx] = val;
    s->origin[idx] = (unsigned char)origin;
}

void rs_unset(RState *s, int idx) {
    if (idx < 0 || idx >= V_N) return;
    s->v[idx] = 0.0;
    s->origin[idx] = 0;
}

int rs_known(const RState *s, int idx) {
    return s->origin[idx] != 0;
}

/* Fill only a still-empty slot. */
static int put(RState *s, int idx, double val) {
    if (s->origin[idx]) return 0;
    if (!finite_num(val)) return 0;
    /* No speed ceiling: a computed superluminal speed is stored as-is. */
    s->v[idx] = val;
    s->origin[idx] = 2;                              /* 2 = computed */
    return 1;
}

double rs_gamma(const RState *s) {
    double b = 0.0;
    if (rs_known(s, V_V))      b = s->v[V_V] / C_SI;
    else if (rs_known(s, V_U)) b = s->v[V_U] / C_SI;
    /* No speed ceiling: just apply the formula. For |b|>=1 the square
       root is not real; sqrt() yields NaN and the caller shows "---". */
    return 1.0 / sqrt(1.0 - b * b);
}

int rs_propagate(RState *s) {
    int total = 0, ch;
    do {
        ch = 0;
        int kv  = rs_known(s, V_V),  kx  = rs_known(s, V_X),
            kxp = rs_known(s, V_XP), kt  = rs_known(s, V_T),
            ktp = rs_known(s, V_TP), ku  = rs_known(s, V_U),
            kup = rs_known(s, V_UP);
        double v = s->v[V_V],  x = s->v[V_X],  xp = s->v[V_XP],
               t = s->v[V_T], tp = s->v[V_TP],  u = s->v[V_U],
              up = s->v[V_UP];
        double b2 = kv ? (v / C_SI) * (v / C_SI) : 1.0;
        /* sqrt(1-b2) is real at |v| <= c, including |v| = c where it is
           exactly 0 (gamma diverges but the inverse factor stays finite).
           Only |v| > c has no real root. */
        int kvreal = kv && b2 <= 1.0 + 1.0e-12;
        if (kvreal) {
            double d = 1.0 - b2;
            double ig = sqrt(d > 0.0 ? d : 0.0);   /* 1/gamma; = 0 at |v| = c */
            /* Forward/inverse Lorentz transform needs gamma = 1/ig,
               finite only below c. At exactly c there is no rest frame,
               so these two stay blank rather than print infinity. */
            if (ig > 1.0e-15) {
                double g = 1.0 / ig;
                if (kx && kt) {
                    ch += put(s, V_XP, g * (x - v * t));
                    ch += put(s, V_TP, g * (t - v * x / (C_SI * C_SI)));
                }
                /* Lorentz inverse: x = g(x'+vt'), t = g(t'+vx'/c^2) */
                if (kxp && ktp) {
                    ch += put(s, V_X, g * (xp + v * tp));
                    ch += put(s, V_T, g * (tp + v * xp / (C_SI * C_SI)));
                }
            }
            /* Cross-frame identities use ig directly, so they stay finite
               at |v| = c: with ig = 0 they reduce to the light-cone
               relation x = v*t (i.e. x = c*t). Computed values feed the
               next iteration exactly like typed ones. */
            if (fabs(v) > 1.0e-9) {
                if (kx && kxp) ch += put(s, V_T,  (x - xp * ig) / v);
                if (kt && ktp) ch += put(s, V_X,  (t - tp * ig) * C_SI * C_SI / v);
                if (kx && ktp) ch += put(s, V_T,  tp * ig + v * x / (C_SI * C_SI));
                if (kt && kxp) ch += put(s, V_X,  xp * ig + v * t);
            }
            /* At |v| = c the transform degenerates to x = v*t and
               x' = -v*t'. Each single coordinate then fixes its partner
               in the same frame; no cross-frame relation survives. */
            if (ig <= 1.0e-15 && fabs(v) > 1.0e-9) {
                if (kx) ch += put(s, V_T,  x / v);
                if (kt) ch += put(s, V_X,  v * t);
                if (kxp) ch += put(s, V_TP, -xp / v);
                if (ktp) ch += put(s, V_XP, -v * tp);
            }
            /* At v = 0 the transform is the identity: x = x', t = t'.
               One coordinate alone is enough; both frames stay independent
               (x never determines t). */
            if (v == 0.0) {
                if (kx)  ch += put(s, V_XP, x);
                if (kxp) ch += put(s, V_X,  xp);
                if (kt)  ch += put(s, V_TP, t);
                if (ktp) ch += put(s, V_T,  tp);
            }
        }

        /* Velocity addition: u' = (u-v)/(1-uv/c^2) and inverses */
        if (kv && ku) {
            double den = 1.0 - u * v / (C_SI * C_SI);
            if (fabs(den) > 1.0e-15) ch += put(s, V_UP, (u - v) / den);
        }
        if (kv && kup) {
            double den = 1.0 + up * v / (C_SI * C_SI);
            if (fabs(den) > 1.0e-15) ch += put(s, V_U, (up + v) / den);
        }
        if (ku && kup) {
            double den = 1.0 - u * up / (C_SI * C_SI);
            if (fabs(den) > 1.0e-15) ch += put(s, V_V, (u - up) / den);
        }
        /* v from a complete event pair:
           v = (t'x - x't) / (t't - x'x/c^2) */
        if (kx && kt && kxp && ktp) {
            double den = tp * t - xp * x / (C_SI * C_SI);
            if (fabs(den) > 1.0e-15) {
                double cand = (tp * x - xp * t) / den;
                ch += put(s, V_V, cand);   /* no speed ceiling on computed v */
            }
        }
        total += ch;
    } while (ch);
    return total;
}

int rs_recompute(RState *s) {
    double iv[V_N];
    unsigned char ink[V_N];
    for (int i = 0; i < V_N; i++) {
        iv[i]  = s->v[i];
        ink[i] = (s->origin[i] == 1);                /* keep only user inputs */
    }
    for (int i = 0; i < V_N; i++) { s->v[i] = 0.0; s->origin[i] = 0; }
    for (int i = 0; i < V_N; i++) if (ink[i]) rs_set(s, i, iv[i], 1);
    return rs_propagate(s);
}

const char *rs_label(int idx) {
    static const char *labels[V_N] = { "x", "x'", "t", "t'", "v", "u", "u'" };
    return (idx >= 0 && idx < V_N) ? labels[idx] : "";
}

const char *rs_unit(int idx) {
    if (idx == V_X || idx == V_XP) return "m";
    if (idx == V_T || idx == V_TP) return "s";
    return "m/s";
}
