#include "ir_engine_c.h"

#include <math.h>

IrJoystickOutput ir_c_eval_joystick(float raw_dx, float raw_dy, float max_radius, float deadzone) {
    IrJoystickOutput out = {0.0f, 0.0f, 0.0f};
    if (max_radius <= 0.001f) {
        return out;
    }
    float nx = raw_dx / max_radius;
    float ny = raw_dy / max_radius;
    float len = sqrtf(nx * nx + ny * ny);
    if (len < deadzone || len < 1e-5f) {
        return out;
    }
    float clamped = len > 1.0f ? 1.0f : len;
    float dz = deadzone < 0.9f ? deadzone : 0.9f;
    float rescaled = (clamped - dz) / (1.0f - dz);
    float smooth = rescaled * (0.35f + 0.65f * rescaled);
    out.x = (nx / len) * smooth;
    out.y = (ny / len) * smooth;
    out.magnitude = smooth;
    return out;
}

float ir_c_clamp_dt(float raw_dt) {
    if (!(raw_dt > 0.0f)) {
        return 0.016f;
    }
    return raw_dt > 0.05f ? 0.05f : raw_dt;
}
