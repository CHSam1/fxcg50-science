#ifndef SOLVER_H
#define SOLVER_H

#include "solve.h"
#include "galileo.h"
#include "dilation.h"

typedef struct SolverView SolverView;

/* Generic table view so one screen driver can run all solvers.
   Field order of the 7-field solvers is identical in both enums:
   0=x 1=x' 2=t 3=t' 4=v 5=u 6=u'.  Indices >= speed_first are speeds.
   speed_in_c = 1: rows [speed_first..speed_last] are beta=v/c, SI value
                   alongside (Lorentz, Dilation); c shown inline.
   speed_in_c = 0: rows [speed_first..speed_last] are SI m/s (Galilean);
                   "m/s" appears in the right-hand Unit column.
   An explicit range is needed because v is row 0 in the Dilation view,
   but row 4 in the Lorentz / Galilean views.

   delta_mode: Lorentz only. The Lorentz transform is linear, so the same
   kernel solves coordinate DIFFERENCES between two events; F3 only renames
   the labels to Δx,Δx',Δt,Δt',... and adds a simultaneity verdict.        */
struct SolverView {
    const char *title;
    const char *badge;              /* short text at top-right of title bar */
    int n;                          /* number of fields */
    int speed_first;                /* first speed row, inclusive */
    int speed_last;                 /* last speed row, inclusive */
    int speed_in_c;                 /* 1 = beta input, 0 = SI m/s input */
    int delta_mode;                 /* 1 = labels shown as Δ-quantities */
    int delta_ok;                   /* 1 = solver supports Δ mode (Lorentz) */
    void *st;                       /* RState* / GState* / TDState* */
    void  (*clear)(void *);
    void  (*set)(void *, int, double, int);
    void  (*unset)(void *, int);
    int   (*known)(const void *, int);
    int   (*origin)(const void *, int);
    double (*value)(const void *, int);
    int   (*recompute)(void *);
    const char *(*label)(int);
    const char *(*unit)(int);
    void  (*info)(const SolverView *, char *, int); /* info line */
};

void lorentz_view(SolverView *v, RState *st);
void galileo_view(SolverView *v, GState *st);
void dilation_view(SolverView *v, TDState *st);

/* Unit policy for the shared table, kept pure so PC tests can check it:
   Lorentz speeds show beta and convert typed beta to SI; Galilean speeds
   are plain SI m/s and show "m/s" in the Unit column. */
int  sv_uses_beta(const SolverView *v, int i);
double sv_display_value(const SolverView *v, int i, double si);
const char *sv_display_unit(const SolverView *v, int i);
double sv_input_value(const SolverView *v, int i, double entered);

/* Display label: adds a Δ prefix in delta_mode. Pure, testable on PC. */
void sv_label(const SolverView *v, int i, char *buf, int cap);

/* Navigation, derived from origin[] (2 = computed / read-only). */
int sv_editable(const SolverView *v, int i);
int sv_step(const SolverView *v, int from, int delta);

/* Screen driver: runs until EXIT, then returns to the front menu.
   F3 toggles delta_mode when the view allows it. */
void run_solver_screen(SolverView *v);

#endif
