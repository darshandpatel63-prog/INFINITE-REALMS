//! Authoritative pure-`std` Rust core for INFINITE REALMS.
//!
//! Boundary rules (Part B Section B3):
//! - Zero external crate dependencies so unit tests run offline and cleanly in CI.
//! - Every `extern "C"` entrypoint wraps logic in `std::panic::catch_unwind`.
//! - Only plain `#[repr(C)]` types / scalars cross the C ABI.

use std::panic::{catch_unwind, AssertUnwindSafe};

pub mod rng;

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
