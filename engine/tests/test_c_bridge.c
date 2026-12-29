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
    /* 1. Inside deadzone must snap strictly to zero. */
    IrJoystickOutput o0 = ir_c_eval_joystick(3.0f, 2.0f, 100.0f, 0.08f);
    REQUIRE(fabsf(o0.x) < 1e-6f && fabsf(o0.y) < 1e-6f && fabsf(o0.magnitude) < 1e-6f,
            "deadzone did not zero output");

    /* 2. Past full radius must clamp radially to magnitude == 1.0. */
    IrJoystickOutput o1 = ir_c_eval_joystick(200.0f, 200.0f, 100.0f, 0.08f);
    REQUIRE(fabsf(o1.magnitude - 1.0f) < 1e-4f, "radial clamp failed");
    REQUIRE(o1.x > 0.7f && o1.y > 0.7f, "direction sign/ratio wrong");

    /* 3. Mid-drag produces smooth proportional magnitude (0 < mag < 1). */
    IrJoystickOutput o2 = ir_c_eval_joystick(0.0f, -54.0f, 100.0f, 0.08f);
    REQUIRE(o2.magnitude > 0.1f && o2.magnitude < 0.9f, "mid-drag magnitude out of range");
    REQUIRE(o2.y < -0.1f && fabsf(o2.x) < 1e-5f, "mid-drag direction wrong");

    /* 4. Zero radius never divides by zero or produces NaN. */
    IrJoystickOutput o3 = ir_c_eval_joystick(10.0f, 10.0f, 0.0f, 0.08f);
    REQUIRE(o3.x == 0.0f && o3.y == 0.0f && o3.magnitude == 0.0f, "zero radius guard failed");

    /* 5. Delta-time clamp bounds spikes and negative values. */
    REQUIRE(ir_c_clamp_dt(-1.0f) > 0.0f, "negative dt not clamped");
    REQUIRE(ir_c_clamp_dt(5.0f) <= 0.1f, "huge dt not clamped");
    REQUIRE(fabsf(ir_c_clamp_dt(0.016f) - 0.016f) < 1e-5f, "normal dt altered");

    printf("C_BRIDGE_TEST_OK deadzone=0 clamp=1.0 mid=%.3f\n", o2.magnitude);
    return 0;
}
