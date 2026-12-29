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

/*
 * Computes radial-clamped analog joystick vector with deadzone and smooth curve.
 * raw_dx / raw_dy are pixel offsets from the joystick center; max_radius is in pixels.
 */
IrJoystickOutput ir_c_eval_joystick(float raw_dx, float raw_dy, float max_radius, float deadzone);

/* Clamps frame delta time safely to prevent physics tunneling on stalls. */
float ir_c_clamp_dt(float raw_dt);

#ifdef __cplusplus
}
#endif

#endif /* IR_ENGINE_C_H */
