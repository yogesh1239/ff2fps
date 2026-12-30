#include "pace.h"
#include <math.h>
/* Follows a short average so one uneven frame does not jerk the camera, and carries the
   difference to real time forward so game speed stays exact. */
unsigned pace_next(pace_t *p, double dt, unsigned native)
{
    double unit = 1.0 / native;
    if (!(dt > 0)) return native;
    if (dt > 0.1) { *p = (pace_t){0}; return PACE_MIN_FPS; } /* load hitch: drop the time, as the game does */
    p->avg = p->avg ? p->avg + (dt - p->avg) / 8 : dt;
    double owed = p->debt + dt, step = p->avg + 0.2 * (owed - p->avg);
    unsigned n = (unsigned)lround(1 / fmax(step, unit));
    if (n < PACE_MIN_FPS) n = PACE_MIN_FPS;
    /* 30 and 60 are reserved: seeing one means the game itself changed the rate. */
    if ((n == 30 || n == 60) && n != native) n += step * n < 1 ? 1 : -1;
    p->debt = fmin(0.1, fmax(-0.1, owed - 1.0 / n)); /* enough for any change of rate; bounded for when 20 fps is not reached */
    return n;
}
