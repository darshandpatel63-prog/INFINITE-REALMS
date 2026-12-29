#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "ir_engine_c.h"

#define REQUIRE(cond, msg)                                                      \
    do {                                                                        \
        if (!(cond)) {                                                          \
            fprintf(stderr, "C_BRIDGE_TEST_FAIL: %s (%s:%d)\n", msg, __FILE__,  \
                    __LINE__);                                                  \
            return 1;                                                           \
        }                                                                       \
    } while (0)

int main(void) {
    IrJoystickOutput o0 = ir_c_eval_joystick(3.0f, 2.0f, 100.0f, 0.08f);
    REQUIRE(fabsf(o0.x) < 1e-6f && fabsf(o0.y) < 1e-6f && fabsf(o0.magnitude) < 1e-6f,
            "deadzone did not zero output");

    IrJoystickOutput o1 = ir_c_eval_joystick(200.0f, 200.0f, 100.0f, 0.08f);
    REQUIRE(fabsf(o1.magnitude - 1.0f) < 1e-4f, "radial clamp failed");
    REQUIRE(o1.x > 0.7f && o1.y > 0.7f, "direction sign/ratio wrong");

    IrJoystickOutput o2 = ir_c_eval_joystick(0.0f, -54.0f, 100.0f, 0.08f);
    REQUIRE(o2.magnitude > 0.1f && o2.magnitude < 0.9f, "mid-drag magnitude out of range");
    REQUIRE(o2.y < -0.1f && fabsf(o2.x) < 1e-5f, "mid-drag direction wrong");

    IrJoystickOutput o3 = ir_c_eval_joystick(10.0f, 10.0f, 0.0f, 0.08f);
    REQUIRE(o3.x == 0.0f && o3.y == 0.0f && o3.magnitude == 0.0f, "zero radius guard failed");

    REQUIRE(ir_c_clamp_dt(-1.0f) > 0.0f, "negative dt not clamped");
    REQUIRE(ir_c_clamp_dt(5.0f) <= 0.1f, "huge dt not clamped");
    REQUIRE(fabsf(ir_c_clamp_dt(0.016f) - 0.016f) < 1e-5f, "normal dt altered");

    /* New geometry & smoothing helpers */
    REQUIRE(fabsf(ir_c_dist_xz(0.0f, 0.0f, 3.0f, 4.0f) - 5.0f) < 1e-4f, "dist_xz failed");
    float ang = ir_c_lerp_angle(3.10f, -3.10f, 0.5f);
    REQUIRE(fabsf(fabsf(ang) - 3.14159f) < 0.05f, "lerp_angle did not wrap shortest arc");
    REQUIRE(fabsf(ir_c_smoothstep(0.0f, 1.0f, 0.5f) - 0.5f) < 1e-4f, "smoothstep midpoint failed");

    printf("C_BRIDGE_TEST_OK deadzone=0 clamp=1.0 mid=%.3f\n", o2.magnitude);
    return 0;
}
