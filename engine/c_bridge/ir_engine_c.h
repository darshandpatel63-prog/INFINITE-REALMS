#ifndef IR_ENGINE_C_H
#define IR_ENGINE_C_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct IrJoystickOutput {
    float x;
    float y;
    float magnitude;
} IrJoystickOutput;

/* Radial-clamped analog joystick vector with deadzone and smooth curve. */
IrJoystickOutput ir_c_eval_joystick(float raw_dx, float raw_dy, float max_radius, float deadzone);

/* Clamps frame delta time safely to prevent physics tunneling on stalls. */
float ir_c_clamp_dt(float raw_dt);

/* Horizontal XZ Euclidean distance between two world points. */
float ir_c_dist_xz(float ax, float az, float bx, float bz);

/* Smooth angle interpolation in radians along shortest wrap-around arc. */
float ir_c_lerp_angle(float current_rad, float target_rad, float alpha);

/* Standard smoothstep interpolation clamped to [0, 1]. */
float ir_c_smoothstep(float edge0, float edge1, float x);

#ifdef __cplusplus
}
#endif

#endif /* IR_ENGINE_C_H */
