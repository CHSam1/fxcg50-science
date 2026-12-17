/* Pure constraint solver for Galilean relativity (SI units).
   x,x' in metres; t,t' in seconds; v,u,u' in m/s.
   Transform x' = x-vt, t'=t, u'=u-v; inverse x = x'+vt', t=t', u=u'+v.
   No platform headers: same file used by add-in and PC regression test. */
#include "galileo.h"
#include <math.h>

static int finite_num(double x) {
    return (x == x) && (x < 1.0e300) && (x > -1.0e300);
}

void gs_clear(GState *s) {
    for (int i = 0; i < G_N; i++) { s->v[i] = 0.0; s->origin[i] = 0; }
}

void gs_set(GState *s, int idx, double val, int origin) {
    if (idx < 0 || idx >= G_N) return;
    if (!finite_num(val)) return;
    /* No speed ceiling in Galilean relativity: any finite value is accepted. */
    s->v[idx] = val;
    s->origin[idx] = (unsigned char)origin;
}

void gs_unset(GState *s, int idx) {
    if (idx < 0 || idx >= G_N) return;
    s->v[idx] = 0.0;
    s->origin[idx] = 0;
}

int gs_known(const GState *s, int idx) {
    return s->origin[idx] != 0;
}

/* Fill only a still-empty slot. */
static int put(GState *s, int idx, double val) {
    if (s->origin[idx]) return 0;
    if (!finite_num(val)) return 0;
    s->v[idx] = val;
    s->origin[idx] = 2;                              /* 2 = computed */
    return 1;
}

int gs_propagate(GState *s) {
    int total = 0, ch;
    do {
        ch = 0;
        int kv  = gs_known(s, G_V),  kx  = gs_known(s, G_X),
            kxp = gs_known(s, G_XP), kt  = gs_known(s, G_T),
            ktp = gs_known(s, G_TP), ku  = gs_known(s, G_U),
            kup = gs_known(s, G_UP);
        double v = s->v[G_V],  x = s->v[G_X],  xp = s->v[G_XP],
               t = s->v[G_T], tp = s->v[G_TP],  u = s->v[G_U],
              up = s->v[G_UP];

        /* Absolute time: t' = t in both directions. Unconditional. */
        if (kt) ch += put(s, G_TP, t);
        if (ktp) ch += put(s, G_T, tp);

        /* Forward x' = x - v t, inverse x = x' + v t'.
           Since t' = t, either known time can serve both directions. */
        if (kv && kx && kt)  ch += put(s, G_XP, x - v * t);
        if (kv && kx && ktp) ch += put(s, G_XP, x - v * tp);
        if (kv && kxp && kt) ch += put(s, G_X,  xp + v * t);
        if (kv && kxp && ktp)ch += put(s, G_X,  xp + v * tp);

        /* v = (x - x')/t using either frame's time (they are equal). */
        if (kx && kxp && kt  && fabs(t)  > 1.0e-12) ch += put(s, G_V, (x - xp) / t);
        if (kx && kxp && ktp && fabs(tp) > 1.0e-12) ch += put(s, G_V, (x - xp) / tp);

        /* t = (x - x')/v; t' = t follows on the next iteration. */
        if (kx && kxp && kv && fabs(v) > 1.0e-12) {
            ch += put(s, G_T,  (x - xp) / v);
            ch += put(s, G_TP, (x - xp) / v);
        }

        /* v = 0 identity: the two frames coincide, so every primed
           coordinate equals its unprimed counterpart. */
        if (kv && v == 0.0) {
            if (kx)  ch += put(s, G_XP, x);
            if (kxp) ch += put(s, G_X,  xp);
            if (ku)  ch += put(s, G_UP, u);
            if (kup) ch += put(s, G_U,  up);
        }

        /* Galilean velocity addition: u' = u - v, u = u' + v, v = u - u'. */
        if (ku && kv)  ch += put(s, G_UP, u - v);
        if (kup && kv) ch += put(s, G_U,  up + v);
        if (ku && kup) ch += put(s, G_V,  u - up);

        total += ch;
    } while (ch);
    return total;
}

int gs_recompute(GState *s) {
    double iv[G_N];
    unsigned char ink[G_N];
    for (int i = 0; i < G_N; i++) {
        iv[i]  = s->v[i];
        ink[i] = (s->origin[i] == 1);                /* keep only user inputs */
    }
    for (int i = 0; i < G_N; i++) { s->v[i] = 0.0; s->origin[i] = 0; }
    for (int i = 0; i < G_N; i++) if (ink[i]) gs_set(s, i, iv[i], 1);
    return gs_propagate(s);
}

const char *gs_label(int idx) {
    static const char *labels[G_N] = { "x", "x'", "t", "t'", "v", "u", "u'" };
    return (idx >= 0 && idx < G_N) ? labels[idx] : "";
}

const char *gs_unit(int idx) {
    if (idx == G_X || idx == G_XP) return "m";
    if (idx == G_T || idx == G_TP) return "s";
    return "m/s";
}
