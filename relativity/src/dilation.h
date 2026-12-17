#ifndef DILATION_H
#define DILATION_H

/* Pure constraint solver for time dilation / length contraction (IB A.5).
   dt0 = proper time (co-located events in the clock's rest frame)
   dt  = gamma * dt0       (measured in a frame where the clock moves)
   L0  = proper length (body at rest)
   L   = L0 / gamma        (measured along the direction of motion)
   gamma = 1/sqrt(1 - v^2/c^2); |v| >= c has no finite gamma.
   Internally v is SI m/s; the shared view displays it as beta=v/c.
   No platform headers: used by both the add-in and PC regression tests. */

enum { TD_V = 0, TD_DT0, TD_DT, TD_L0, TD_L, TD_N };

typedef struct {
    double v[TD_N];
    unsigned char origin[TD_N]; /* 0=blank, 1=user input, 2=auto-computed */
} TDState;

void        td_clear(TDState *s);
void        td_set(TDState *s, int idx, double val, int origin);
void        td_unset(TDState *s, int idx);
int         td_known(const TDState *s, int idx);
int         td_propagate(TDState *s);   /* number of newly solved values */
int         td_recompute(TDState *s);
double      td_gamma(const TDState *s); /* 0 when unavailable/infinite */
int         td_inconsistent(const TDState *s); /* conflicting gamma sources */
const char *td_label(int idx);
const char *td_unit(int idx);

#endif
