#ifndef GALILEO_H
#define GALILEO_H

/* Pure constraint solver for Galilean relativity (SI units).
   x,x' in metres; t,t' in seconds; v,u,u' in m/s.
   Same 7-field shape as the Lorentz solver so the UI can be shared.
   No platform headers: used by both add-in and PC regression test.

   Transform: x' = x - v t,  t' = t,  u' = u - v.
   Inverse:   x  = x' + v t', t  = t', u  = u' + v.
   There is no c in Galilean relativity and no speed ceiling.
   Speeds are plain SI m/s here; the beta(c) display belongs only to
   the Lorentz view and is handled by the shared screen driver.        */

enum { G_X = 0, G_XP, G_T, G_TP, G_V, G_U, G_UP, G_N };

typedef struct {
    double v[G_N];
    unsigned char origin[G_N]; /* 0=blank, 1=user input, 2=auto-computed */
} GState;

void        gs_clear(GState *s);
void        gs_set(GState *s, int idx, double val, int origin);
void        gs_unset(GState *s, int idx);
int         gs_known(const GState *s, int idx);
int         gs_propagate(GState *s);   /* returns number of newly solved values */
int         gs_recompute(GState *s);
const char *gs_label(int idx);
const char *gs_unit(int idx);

#endif
