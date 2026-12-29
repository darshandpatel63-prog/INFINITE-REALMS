#include "ir_engine_c.h"

#include <math.h>

IrJoystickOutput ir_c_eval_joystick(float raw_dx, float raw_dy, float max_radius, float deadzone) {
    IrJoystickOutput out;
    out.x = 0.0f;
    out.y = 0.0f;
    out.magnitude = 0.0f;

    if (max_radius <= 1e-4f) {
        return out;
    }

    float len = sqrtf(raw_dx * raw_dx + raw_dy * raw_dy);
    if (len <= 1e-6f) {
        return out;
    }

    float norm = len / max_radius;
    if (norm > 1.0f) {
        norm = 1.0f;
    }

    if (deadzone < 0.0f) deadzone = 0.0f;
    if (deadzone > 0.9f) deadzone = 0.9f;
    if (norm <= deadzone) {
        return out;
    }

    float rescaled = (norm - deadzone) / (1.0f - deadzone);
    float smooth = rescaled * (0.45f + 0.55f * rescaled);
    float dir_x = raw_dx / len;
    float dir_y = raw_dy / len;

    out.x = dir_x * smooth;
    out.y = dir_y * smooth;
    out.magnitude = smooth;
    return out;
}

float ir_c_clamp_dt(float raw_dt) {
    if (raw_dt < 0.0001f) return 0.0001f;
    if (raw_dt > 0.05f) return 0.05f;
    return raw_dt;
}

float ir_c_dist_xz(float ax, float az, float bx, float bz) {
    float dx = ax - bx;
    float dz = az - bz;
    return sqrtf(dx * dx + dz * dz);
}

float ir_c_lerp_angle(float current_rad, float target_rad, float alpha) {
    const float pi = 3.14159265358979323846f;
    const float tau = 6.28318530717958647692f;
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;
    float diff = fmodf(target_rad - current_rad, tau);
    if (diff > pi) diff -= tau;
    if (diff < -pi) diff += tau;
    return current_rad + diff * alpha;
}

float ir_c_smoothstep(float edge0, float edge1, float x) {
    float denom = edge1 - edge0;
    if (fabsf(denom) < 1e-6f) return x >= edge1 ? 1.0f : 0.0f;
    float t = (x - edge0) / denom;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return t * t * (3.0f - 2.0f * t);
}
