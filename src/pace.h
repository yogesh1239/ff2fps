#pragma once
#define PACE_MIN_FPS 20
typedef struct { double avg, debt; } pace_t;
/* Frame rate (whole number, as the game stores it) for an update covering dt real seconds. */
unsigned pace_next(pace_t *p, double dt, unsigned native);
