#include <assert.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "infinite_realms_core.h"

int main(void) {
    uint32_t abi = ir_core_abi_version();
    assert(abi == IR_CORE_ABI_VERSION);

    uint64_t tok1 = 0, tok2 = 0;
    assert(ir_core_health_check(42u, NULL) == IR_STATUS_NULL_PTR);
    assert(ir_core_health_check(42u, &tok1) == IR_STATUS_OK);
    assert(ir_core_health_check(42u, &tok2) == IR_STATUS_OK);
    assert(tok1 == tok2);
    assert(tok1 != 0u);

    uint64_t s1 = ir_core_chunk_seed(12345u, 3, -7);
    uint64_t s2 = ir_core_chunk_seed(12345u, 3, -7);
    uint64_t s3 = ir_core_chunk_seed(12345u, -7, 3);
    assert(s1 == s2);
    assert(s1 != s3);

    /* Save schema v3 + v2 backward compatibility */
    assert(ir_save_schema_version() == 3u);

    IrSaveRecordV2 rec2;
    memset(&rec2, 0, sizeof(rec2));
    rec2.world_seed = 20261229ULL;
    rec2.slot_id = 0u;
    rec2.pos_x = 12.5f;
    rec2.pos_y = 3.0f;
    rec2.pos_z = -8.25f;
    rec2.health = 95.0f;
    rec2.stamina = 80.0f;
    rec2.playtime_sec = 42.0f;
    rec2.oxygen = 98.0f;
    rec2.temperature_c = 19.5f;
    rec2.body_id = 1u;
    rec2.flags = 7u;

    const char *path2 = "/tmp/ir_c_abi_save_test_v2.irsv";
    assert(ir_save_write_v2(NULL, &rec2) == IR_STATUS_NULL_PTR);
    assert(ir_save_write_v2(path2, &rec2) == IR_STATUS_OK);
    IrSaveRecordV2 loaded2;
    int32_t used_bak = 99;
    assert(ir_save_read_v2(path2, &loaded2, &used_bak) == IR_STATUS_OK);
    assert(used_bak == 0);
    assert(loaded2.world_seed == rec2.world_seed);
    assert(loaded2.pos_x == rec2.pos_x);
    remove(path2);

    /* Save v3 round-trip + Silent Relay fields */
    IrSaveRecordV3 rec3;
    memset(&rec3, 0, sizeof(rec3));
    rec3.world_seed = 20261229ULL;
    rec3.slot_id = 0u;
    rec3.pos_x = -2.0f;
    rec3.pos_y = 5.5f;
    rec3.pos_z = -34.0f;
    rec3.health = 100.0f;
    rec3.stamina = 92.0f;
    rec3.oxygen = 99.0f;
    rec3.body_id = 1u;
    rec3.mission_briefed = 1u;
    rec3.scanned_mask = 7u;
    rec3.repaired_mask = 3u;
    rec3.transmitted = 1u;
    rec3.mission_stage = 4u;
    rec3.xp = 250u;
    rec3.alloy_plates = 4u;
    rec3.crystal_shards = 3u;
    rec3.day_time_norm = 0.50f;
    rec3.quality_level = 2u;

    const char *path3 = "/tmp/ir_c_abi_save_test_v3.irsv";
    assert(ir_save_write_v3(path3, &rec3) == IR_STATUS_OK);
    IrSaveRecordV3 loaded3;
    assert(ir_save_read_v3(path3, &loaded3, &used_bak) == IR_STATUS_OK);
    assert(used_bak == 0);
    assert(loaded3.mission_stage == 4u && loaded3.xp == 250u && loaded3.alloy_plates == 4u);
    assert(loaded3.crystal_shards == 3u);
    remove(path3);

    /* Silent Relay mission evaluator */
    IrMissionStatus ms = ir_mission_eval_silent_relay(1u, 7u, 3u, 1u);
    assert(ms.stage == 4u && ms.complete == 1u && ms.xp_reward == 250u && ms.alloy_reward == 4u);

    /* Aster sun cycle unit vector */
    float sx = 0.0f, sy = 0.0f, sz = 0.0f;
    ir_day_sun_dir(0.25f, &sx, &sy, &sz);
    assert(sy > 0.6f);
    assert(fabsf(sqrtf(sx * sx + sy * sy + sz * sz) - 1.0f) < 1e-3f);

    printf("C_ABI_OK abi=%u health=%" PRIu64 " seed=%" PRIu64 "\n", abi, tok1, s1);
    return 0;
}
