#ifndef INFINITE_REALMS_CORE_H
#define INFINITE_REALMS_CORE_H

/*
 * INFINITE REALMS — Stable C ABI for core (Rust)
 *
 * Contract (Part B Section B3):
 * - Plain C data types only across this boundary.
 * - No Rust panic may unwind across any extern "C" function.
 * - Caller owns all caller-allocated buffers; any future Rust-allocated
 *   buffers must be freed exclusively via the paired ir_core_free_* function.
 * - All deterministic functions produce identical outputs across platforms
 *   for identical inputs.
 * - Bump IR_CORE_ABI_VERSION on any breaking signature/layout change.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define IR_CORE_ABI_VERSION 1u

typedef int32_t IrStatus;

#define IR_STATUS_OK 0
#define IR_STATUS_NULL_PTR 1
#define IR_STATUS_INVALID_ARG 2
#define IR_STATUS_IO_ERROR 3
#define IR_STATUS_CORRUPT_DATA 4
#define IR_STATUS_UNSUPPORTED_VERSION 5
#define IR_STATUS_PANIC 99

/* Returns the C ABI version constant (IR_CORE_ABI_VERSION). */
uint32_t ir_core_abi_version(void);

/* Deterministic SplitMix64 hash mixer. Reproducible on all platforms. */
uint64_t ir_core_mix64(uint64_t value);

/* Deterministic chunk seed derived from world seed and integer chunk coords. */
uint64_t ir_core_chunk_seed(uint64_t world_seed, int32_t chunk_x, int32_t chunk_z);

/*
 * Health check used by Task 0.4 smoke tests on desktop and Android.
 * Writes a deterministic verification token to *out_token.
 * Returns IR_STATUS_NULL_PTR if out_token is NULL.
 */
IrStatus ir_core_health_check(uint64_t seed, uint64_t *out_token);

#ifdef __cplusplus
}
#endif

#endif /* INFINITE_REALMS_CORE_H */
