//! Authoritative pure-`std` Rust core for INFINITE REALMS.
//!
//! Boundary rules (Part B Section B3):
//! - Zero external crate dependencies so unit tests run offline and cleanly in CI.
//! - Every `extern "C"` entrypoint wraps logic in `std::panic::catch_unwind`.
//! - Only plain `#[repr(C)]` types / scalars cross the C ABI.

use std::ffi::CStr;
use std::os::raw::c_char;
use std::panic::{catch_unwind, AssertUnwindSafe};
use std::path::Path;

pub mod combat;
pub mod mission;
pub mod movement;
pub mod rng;
pub mod save;
pub mod space;
pub mod survival;
pub mod terrain;

pub const ABI_VERSION: u32 = 1;

pub const IR_STATUS_OK: i32 = 0;
pub const IR_STATUS_NULL_PTR: i32 = 1;
pub const IR_STATUS_INVALID_ARG: i32 = 2;
pub const IR_STATUS_IO_ERROR: i32 = 3;
pub const IR_STATUS_CORRUPT_DATA: i32 = 4;
pub const IR_STATUS_UNSUPPORTED_VERSION: i32 = 5;
pub const IR_STATUS_PANIC: i32 = 99;

/// Deterministic verification token derived from `seed`.
pub fn health_check_token(seed: u64) -> u64 {
    rng::mix64(seed ^ 0x494E_4649_4E49_5445u64) // "INFINITE"
}

/// Deterministic seed for a terrain chunk `(chunk_x, chunk_z)`.
pub fn chunk_seed(world_seed: u64, chunk_x: i32, chunk_z: i32) -> u64 {
    let x = (chunk_x as u32) as u64;
    let z = (chunk_z as u32) as u64;
    let coords = (x << 32) | z;
    rng::mix64(world_seed ^ rng::mix64(coords.wrapping_add(0x9E37_79B9_7F4A_7C15)))
}

#[no_mangle]
pub extern "C" fn ir_core_abi_version() -> u32 {
    ABI_VERSION
}

#[no_mangle]
pub extern "C" fn ir_core_mix64(value: u64) -> u64 {
    catch_unwind(|| rng::mix64(value)).unwrap_or(0)
}

#[no_mangle]
pub extern "C" fn ir_core_chunk_seed(world_seed: u64, chunk_x: i32, chunk_z: i32) -> u64 {
    catch_unwind(|| chunk_seed(world_seed, chunk_x, chunk_z)).unwrap_or(0)
}

/// Writes a deterministic verification token to `out_token`.
///
/// # Safety
/// `out_token` must be either null (returns `IR_STATUS_NULL_PTR`) or a valid,
/// aligned, writable pointer to a `u64`.
#[no_mangle]
pub unsafe extern "C" fn ir_core_health_check(seed: u64, out_token: *mut u64) -> i32 {
    let result = catch_unwind(AssertUnwindSafe(|| {
        if out_token.is_null() {
            return IR_STATUS_NULL_PTR;
        }
        unsafe {
            *out_token = health_check_token(seed);
        }
        IR_STATUS_OK
    }));
    result.unwrap_or(IR_STATUS_PANIC)
}

#[no_mangle]
pub extern "C" fn ir_save_schema_version() -> u32 {
    save::SAVE_CURRENT_SCHEMA
}

/// Writes a V2 save atomically to UTF-8 path `path_utf8`.
///
/// # Safety
/// `path_utf8` must be a valid NUL-terminated UTF-8 string; `record` must be a valid pointer.
#[no_mangle]
pub unsafe extern "C" fn ir_save_write_v2(
    path_utf8: *const c_char,
    record: *const save::SaveRecordV2,
) -> i32 {
    catch_unwind(AssertUnwindSafe(|| {
        if path_utf8.is_null() || record.is_null() {
            return IR_STATUS_NULL_PTR;
        }
        let Ok(cstr) = (unsafe { CStr::from_ptr(path_utf8) }).to_str() else {
            return IR_STATUS_INVALID_ARG;
        };
        let rec = unsafe { *record };
        match save::write_save_atomic(Path::new(cstr), &rec) {
            Ok(()) => IR_STATUS_OK,
            Err(code) => code,
        }
    }))
    .unwrap_or(IR_STATUS_PANIC)
}

/// Reads and migrates a save from `path_utf8`, falling back to `.bak` on corruption.
///
/// # Safety
/// `path_utf8` must be a valid NUL-terminated UTF-8 string; `out_record` and `out_used_backup`
/// must be valid writable pointers (or null, which returns `IR_STATUS_NULL_PTR`).
#[no_mangle]
pub unsafe extern "C" fn ir_save_read_v2(
    path_utf8: *const c_char,
    out_record: *mut save::SaveRecordV2,
    out_used_backup: *mut i32,
) -> i32 {
    catch_unwind(AssertUnwindSafe(|| {
        if path_utf8.is_null() || out_record.is_null() || out_used_backup.is_null() {
            return IR_STATUS_NULL_PTR;
        }
        let Ok(cstr) = (unsafe { CStr::from_ptr(path_utf8) }).to_str() else {
            return IR_STATUS_INVALID_ARG;
        };
        match save::read_save_with_backup(Path::new(cstr)) {
            Ok((rec, used_bak)) => {
                unsafe {
                    *out_record = rec;
                    *out_used_backup = if used_bak { 1 } else { 0 };
                }
                IR_STATUS_OK
            }
            Err(code) => code,
        }
    }))
    .unwrap_or(IR_STATUS_PANIC)
}

/// Writes a V3 save atomically to UTF-8 path `path_utf8`.
///
/// # Safety
/// `path_utf8` must be a valid NUL-terminated UTF-8 string; `record` must be a valid pointer.
#[no_mangle]
pub unsafe extern "C" fn ir_save_write_v3(
    path_utf8: *const c_char,
    record: *const save::SaveRecordV3,
) -> i32 {
    catch_unwind(AssertUnwindSafe(|| {
        if path_utf8.is_null() || record.is_null() {
            return IR_STATUS_NULL_PTR;
        }
        let Ok(cstr) = (unsafe { CStr::from_ptr(path_utf8) }).to_str() else {
            return IR_STATUS_INVALID_ARG;
        };
        let rec = unsafe { *record };
        match save::write_save_v3_atomic(Path::new(cstr), &rec) {
            Ok(()) => IR_STATUS_OK,
            Err(code) => code,
        }
    }))
    .unwrap_or(IR_STATUS_PANIC)
}

/// Reads and migrates a save (v1/v2/v3 -> v3) from `path_utf8`, falling back to `.bak`.
///
/// # Safety
/// `path_utf8`, `out_record`, and `out_used_backup` must be valid pointers.
#[no_mangle]
pub unsafe extern "C" fn ir_save_read_v3(
    path_utf8: *const c_char,
    out_record: *mut save::SaveRecordV3,
    out_used_backup: *mut i32,
) -> i32 {
    catch_unwind(AssertUnwindSafe(|| {
        if path_utf8.is_null() || out_record.is_null() || out_used_backup.is_null() {
            return IR_STATUS_NULL_PTR;
        }
        let Ok(cstr) = (unsafe { CStr::from_ptr(path_utf8) }).to_str() else {
            return IR_STATUS_INVALID_ARG;
        };
        match save::read_save_v3_with_backup(Path::new(cstr)) {
            Ok((rec, used_bak)) => {
                unsafe {
                    *out_record = rec;
                    *out_used_backup = if used_bak { 1 } else { 0 };
                }
                IR_STATUS_OK
            }
            Err(code) => code,
        }
    }))
    .unwrap_or(IR_STATUS_PANIC)
}

#[no_mangle]
pub extern "C" fn ir_mission_eval_silent_relay(
    briefed: u8,
    scanned_mask: u32,
    repaired_mask: u32,
    transmitted: u8,
) -> mission::MissionStatus {
    catch_unwind(|| {
        mission::eval_silent_relay(briefed != 0, scanned_mask, repaired_mask, transmitted != 0)
    })
    .unwrap_or(mission::MissionStatus {
        stage: 0,
        scanned_count: 0,
        repaired_count: 0,
        transmitted: 0,
        can_transmit: 0,
        complete: 0,
        _pad: 0,
        xp_reward: 0,
        alloy_reward: 0,
    })
}

/// Computes deterministic unit sun direction for Aster day cycle.
///
/// # Safety
/// `out_x`, `out_y`, `out_z` must be valid writable pointers.
#[no_mangle]
pub unsafe extern "C" fn ir_day_sun_dir(
    day_time_norm: f32,
    out_x: *mut f32,
    out_y: *mut f32,
    out_z: *mut f32,
) {
    if out_x.is_null() || out_y.is_null() || out_z.is_null() {
        return;
    }
    let d = catch_unwind(|| mission::day_sun_dir(day_time_norm)).unwrap_or([0.48, 0.42, -0.77]);
    unsafe {
        *out_x = d[0];
        *out_y = d[1];
        *out_z = d[2];
    }
}

#[no_mangle]
pub extern "C" fn ir_move_step(
    current_state: u32,
    stamina: f32,
    input: movement::MoveInput,
) -> movement::MoveOutput {
    catch_unwind(|| {
        let state = match current_state {
            1 => movement::MoveState::Walk,
            2 => movement::MoveState::Sprint,
            3 => movement::MoveState::Jump,
            4 => movement::MoveState::Crouch,
            5 => movement::MoveState::Climb,
            6 => movement::MoveState::Swim,
            7 => movement::MoveState::Fall,
            _ => movement::MoveState::Idle,
        };
        movement::step_movement(state, stamina, input)
    })
    .unwrap_or(movement::MoveOutput {
        state: movement::MoveState::Idle as u32,
        speed_m_s: 0.0,
        stamina,
        jump_impulse: 0.0,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn abi_version_is_pinned() {
        assert_eq!(ir_core_abi_version(), 1);
    }

    #[test]
    fn health_check_handles_null_safely() {
        let rc = unsafe { ir_core_health_check(42, std::ptr::null_mut()) };
        assert_eq!(rc, IR_STATUS_NULL_PTR);
    }

    #[test]
    fn health_check_is_deterministic() {
        let mut a = 0u64;
        let mut b = 0u64;
        assert_eq!(unsafe { ir_core_health_check(42, &mut a) }, IR_STATUS_OK);
        assert_eq!(unsafe { ir_core_health_check(42, &mut b) }, IR_STATUS_OK);
        assert_eq!(a, b);
        assert_eq!(a, health_check_token(42));
        assert_ne!(a, health_check_token(43));
    }

    #[test]
    fn chunk_seed_is_deterministic_and_coordinate_sensitive() {
        let s1 = ir_core_chunk_seed(12345, 3, -7);
        let s2 = ir_core_chunk_seed(12345, 3, -7);
        let s3 = ir_core_chunk_seed(12345, -7, 3);
        let s4 = ir_core_chunk_seed(99999, 3, -7);
        assert_eq!(s1, s2);
        assert_ne!(s1, s3);
        assert_ne!(s1, s4);
    }
}
