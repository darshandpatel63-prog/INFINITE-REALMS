#ifndef INFINITE_REALMS_CORE_H
#define INFINITE_REALMS_CORE_H

/*
 * INFINITE REALMS — Stable C ABI for core (Rust)
 *
 * Contract (Part B Section B3):
 * - Plain C data types only across this boundary.
 * - No Rust panic may unwind across any extern "C" function.
 * - All deterministic functions produce identical outputs across platforms.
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

uint32_t ir_core_abi_version(void);
uint64_t ir_core_mix64(uint64_t value);
uint64_t ir_core_chunk_seed(uint64_t world_seed, int32_t chunk_x, int32_t chunk_z);
IrStatus ir_core_health_check(uint64_t seed, uint64_t *out_token);

typedef struct IrSaveRecordV2 {
    uint64_t world_seed;
    uint32_t slot_id;
    float pos_x;
    float pos_y;
    float pos_z;
    float health;
    float stamina;
    float playtime_sec;
    float oxygen;
    float temperature_c;
    uint32_t body_id;
    uint32_t flags;
} IrSaveRecordV2;

typedef struct IrSaveRecordV3 {
    uint64_t world_seed;
    uint32_t slot_id;
    float pos_x;
    float pos_y;
    float pos_z;
    float health;
    float stamina;
    float playtime_sec;
    float oxygen;
    float temperature_c;
    uint32_t body_id;
    uint32_t flags;
    uint32_t mission_stage;
    uint32_t mission_briefed;
    uint32_t scanned_mask;
    uint32_t repaired_mask;
    uint32_t transmitted;
    uint32_t collected_mask;
    uint32_t xp;
    uint32_t alloy_plates;
    uint32_t crystal_shards;
    uint32_t iron_ore;
    float day_time_norm;
    uint32_t quality_level;
    uint32_t cam_first_person;
} IrSaveRecordV3;

uint32_t ir_save_schema_version(void);
IrStatus ir_save_write_v2(const char *path_utf8, const IrSaveRecordV2 *record);
IrStatus ir_save_read_v2(const char *path_utf8, IrSaveRecordV2 *out_record, int32_t *out_used_backup);
IrStatus ir_save_write_v3(const char *path_utf8, const IrSaveRecordV3 *record);
IrStatus ir_save_read_v3(const char *path_utf8, IrSaveRecordV3 *out_record, int32_t *out_used_backup);

typedef struct IrMissionStatus {
    uint32_t stage;
    uint32_t scanned_count;
    uint32_t repaired_count;
    uint8_t transmitted;
    uint8_t can_transmit;
    uint8_t complete;
    uint8_t _pad;
    uint32_t xp_reward;
    uint32_t alloy_reward;
} IrMissionStatus;

IrMissionStatus ir_mission_eval_silent_relay(
    uint8_t briefed,
    uint32_t scanned_mask,
    uint32_t repaired_mask,
    uint8_t transmitted);

void ir_day_sun_dir(float day_time_norm, float *out_x, float *out_y, float *out_z);

typedef struct IrMoveInput {
    float move_magnitude;
    uint8_t sprint;
    uint8_t crouch;
    uint8_t jump;
    uint8_t grounded;
    uint8_t in_water;
    uint8_t on_ladder;
    float vertical_vel;
    float dt;
} IrMoveInput;

typedef struct IrMoveOutput {
    uint32_t state;
    float speed_m_s;
    float stamina;
    float jump_impulse;
} IrMoveOutput;

IrMoveOutput ir_move_step(uint32_t current_state, float stamina, IrMoveInput input);

#ifdef __cplusplus
}
#endif

#endif /* INFINITE_REALMS_CORE_H */
