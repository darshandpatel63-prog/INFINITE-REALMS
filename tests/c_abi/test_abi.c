#include <assert.h>
#include <inttypes.h>
#include <stdio.h>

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

    printf("C_ABI_OK abi=%u health=%" PRIu64 " seed=%" PRIu64 "\n", abi, tok1, s1);
    return 0;
}
