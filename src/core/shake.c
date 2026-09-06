#include "jarbris/shake.h"

#include <math.h>

void shake_init(Shake *s) {
    s->intensity = 0.0;
    s->duration = 0.0;
    s->elapsed = 0.0;
    s->active = false;
    s->enabled = true;
}

void shake_add(Shake *s, double intensity, double duration) {
    double current = 0.0;
    if (s->active) {
        double t = s->elapsed / s->duration;
        current = s->intensity * (1.0 - t);
    }
    if (intensity < current) /* um shake mais fraco não abafa um mais forte já em andamento */
        return;

    s->intensity = intensity;
    s->duration = duration;
    s->elapsed = 0.0;
    s->active = duration > 0.0;
}

void shake_update(Shake *s, double dt) {
    if (!s->active)
        return;
    s->elapsed += dt;
    if (s->elapsed >= s->duration) {
        s->elapsed = s->duration;
        s->active = false;
    }
}

static double shake_current_amount(const Shake *s) {
    if (!s->active || s->duration <= 0.0)
        return 0.0;
    double t = s->elapsed / s->duration;
    return s->intensity * (1.0 - t);
}

double shake_offset_x(const Shake *s) {
    double amt = shake_current_amount(s);
    return amt <= 0.0 ? 0.0 : amt * sin(s->elapsed * 40.0);
}

double shake_offset_y(const Shake *s) {
    double amt = shake_current_amount(s);
    return amt <= 0.0 ? 0.0 : amt * cos(s->elapsed * 47.0);
}
