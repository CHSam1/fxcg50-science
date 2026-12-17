#ifndef SOLVE_H
#define SOLVE_H

/* SI units: x,x' in metres; t,t' in seconds; v,u,u' in m/s.
   Internally speeds are kept as beta = v/c to avoid huge numbers,
   but the public API takes and returns SI values.                    */
#define C_SI 299792458.0

enum { V_X = 0, V_XP, V_T, V_TP, V_V, V_U, V_UP, V_N };

typedef struct {
    double v[V_N];
    unsigned char origin[V_N]; /* 0=blank, 1=user input, 2=auto-computed */
} RState;

void        rs_clear(RState *s);
void        rs_set(RState *s, int idx, double val, int origin);
void        rs_unset(RState *s, int idx);
int         rs_known(const RState *s, int idx);
int         rs_propagate(RState *s);   /* returns number of newly solved values */
int         rs_recompute(RState *s);   /* keep inputs, redo all computed values */
double      rs_gamma(const RState *s); /* Lorentz factor from known speed */
const char *rs_label(int idx);
const char *rs_unit(int idx);

#endif
