#include <assert.h>
#include <inttypes.h>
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

    /* Save/load C ABI round-trip + schema version check */
    assert(ir_save_schema_version() == 2u);
    IrSaveRecordV2 rec;
    memset(&rec, 0, sizeof(rec));
    rec.world_seed = 20261229ULL;
    rec.slot_id = 0u;
    rec.pos_x = 12.5f;
    rec.pos_y = 3.0f;
    rec.pos_z = -8.25f;
    rec.health = 95.0f;
    rec.stamina = 80.0f;
    rec.playtime_sec = 42.0f;
    rec.oxygen = 98.0f;
    rec.temperature_c = 19.5f;
    rec.body_id = 1u;
    rec.flags = 7u;

    const char *path = "/tmp/ir_c_abi_save_test.irsv";
    assert(ir_save_write_v2(NULL, &rec) == IR_STATUS_NULL_PTR);
    assert(ir_save_write_v2(path, &rec) == IR_STATUS_OK);

    IrSaveRecordV2 loaded;
    int32_t used_bak = 99;
    assert(ir_save_read_v2(path, &loaded, &used_bak) == IR_STATUS_OK);
    assert(used_bak == 0);
    assert(loaded.world_seed == rec.world_seed);
    assert(loaded.pos_x == rec.pos_x);
    assert(loaded.body_id == 1u);
    assert(loaded.flags == 7u);
    remove(path);

    printf("C_ABI_OK abi=%u health=%" PRIu64 " seed=%" PRIu64 "\n", abi, tok1, s1);
    return 0;
}
