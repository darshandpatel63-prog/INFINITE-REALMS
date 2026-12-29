//! Versioned, checksummed, atomic save system with v1->v2 migration and backup recovery.
//!
//! Format (`IRSV`, little-endian):
//! - bytes 0..4:   magic `b"IRSV"`
//! - bytes 4..8:   `schema_version` (`u32`, current = 2)
//! - bytes 8..12:  `payload_len` (`u32`)
//! - bytes 12..16: IEEE `crc32` of payload bytes (`u32`)
//! - bytes 16..:   payload bytes
//!
//! Safety guarantees (Part B Section B3):
//! - Atomic write: write `.tmp` -> `sync_all()` -> preserve previous `.bak` -> rename `.tmp`.
//! - Corrupt primary save is NEVER deleted; reader falls back to `.bak` and reports `used_backup=true`.

use std::fs::{self, File};
use std::io::{Read, Write};
use std::path::{Path, PathBuf};

use crate::{
    IR_STATUS_CORRUPT_DATA, IR_STATUS_INVALID_ARG, IR_STATUS_IO_ERROR,
    IR_STATUS_UNSUPPORTED_VERSION,
};

pub const SAVE_MAGIC: &[u8; 4] = b"IRSV";
pub const SAVE_HEADER_LEN: usize = 16;
pub const SAVE_SCHEMA_V1: u32 = 1;
pub const SAVE_SCHEMA_V2: u32 = 2;
pub const SAVE_CURRENT_SCHEMA: u32 = SAVE_SCHEMA_V2;
pub const SAVE_V1_PAYLOAD_LEN: usize = 36;
pub const SAVE_V2_PAYLOAD_LEN: usize = 52;
pub const MAX_SAVE_SLOTS: u32 = 3;

/// Plain C-compatible V2 save record (52 bytes serialized).
#[repr(C)]
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct SaveRecordV2 {
    pub world_seed: u64,
    pub slot_id: u32,
    pub pos_x: f32,
    pub pos_y: f32,
    pub pos_z: f32,
    pub health: f32,
    pub stamina: f32,
    pub playtime_sec: f32,
    pub oxygen: f32,
    pub temperature_c: f32,
    pub body_id: u32,
    pub flags: u32,
}

impl SaveRecordV2 {
    pub fn default_new_game(world_seed: u64, slot_id: u32) -> Self {
        Self {
            world_seed,
            slot_id,
            pos_x: 0.0,
            pos_y: 2.0,
            pos_z: 0.0,
            health: 100.0,
            stamina: 100.0,
            playtime_sec: 0.0,
            oxygen: 100.0,
            temperature_c: 20.0,
            body_id: 1, // Varuna-Minor
            flags: 0,
        }
    }
}

/// IEEE CRC32 checksum (no external crate needed).
pub fn crc32_ieee(bytes: &[u8]) -> u32 {
    let mut crc: u32 = 0xFFFF_FFFF;
    for &b in bytes {
        crc ^= b as u32;
        for _ in 0..8 {
            if (crc & 1) != 0 {
                crc = (crc >> 1) ^ 0xEDB8_8320;
            } else {
                crc >>= 1;
            }
        }
    }
    !crc
}

pub fn encode_v1(rec: &SaveRecordV2) -> Vec<u8> {
    let mut payload = Vec::with_capacity(SAVE_V1_PAYLOAD_LEN);
    payload.extend_from_slice(&rec.world_seed.to_le_bytes());
    payload.extend_from_slice(&rec.slot_id.to_le_bytes());
    payload.extend_from_slice(&rec.pos_x.to_le_bytes());
    payload.extend_from_slice(&rec.pos_y.to_le_bytes());
    payload.extend_from_slice(&rec.pos_z.to_le_bytes());
    payload.extend_from_slice(&rec.health.to_le_bytes());
    payload.extend_from_slice(&rec.stamina.to_le_bytes());
    payload.extend_from_slice(&rec.playtime_sec.to_le_bytes());
    debug_assert_eq!(payload.len(), SAVE_V1_PAYLOAD_LEN);
    wrap_header(SAVE_SCHEMA_V1, &payload)
}

pub fn encode_v2(rec: &SaveRecordV2) -> Vec<u8> {
    let mut payload = Vec::with_capacity(SAVE_V2_PAYLOAD_LEN);
    payload.extend_from_slice(&rec.world_seed.to_le_bytes());
    payload.extend_from_slice(&rec.slot_id.to_le_bytes());
    payload.extend_from_slice(&rec.pos_x.to_le_bytes());
    payload.extend_from_slice(&rec.pos_y.to_le_bytes());
    payload.extend_from_slice(&rec.pos_z.to_le_bytes());
    payload.extend_from_slice(&rec.health.to_le_bytes());
    payload.extend_from_slice(&rec.stamina.to_le_bytes());
    payload.extend_from_slice(&rec.playtime_sec.to_le_bytes());
    payload.extend_from_slice(&rec.oxygen.to_le_bytes());
    payload.extend_from_slice(&rec.temperature_c.to_le_bytes());
    payload.extend_from_slice(&rec.body_id.to_le_bytes());
    payload.extend_from_slice(&rec.flags.to_le_bytes());
    debug_assert_eq!(payload.len(), SAVE_V2_PAYLOAD_LEN);
    wrap_header(SAVE_SCHEMA_V2, &payload)
}

fn wrap_header(schema_version: u32, payload: &[u8]) -> Vec<u8> {
    let mut out = Vec::with_capacity(SAVE_HEADER_LEN + payload.len());
    out.extend_from_slice(SAVE_MAGIC);
    out.extend_from_slice(&schema_version.to_le_bytes());
    out.extend_from_slice(&(payload.len() as u32).to_le_bytes());
    out.extend_from_slice(&crc32_ieee(payload).to_le_bytes());
    out.extend_from_slice(payload);
    out
}

#[inline]
fn read_u32(bytes: &[u8], off: usize) -> u32 {
    u32::from_le_bytes([bytes[off], bytes[off + 1], bytes[off + 2], bytes[off + 3]])
}

#[inline]
fn read_u64(bytes: &[u8], off: usize) -> u64 {
    u64::from_le_bytes([
        bytes[off],
        bytes[off + 1],
        bytes[off + 2],
        bytes[off + 3],
        bytes[off + 4],
        bytes[off + 5],
        bytes[off + 6],
        bytes[off + 7],
    ])
}

#[inline]
fn read_f32(bytes: &[u8], off: usize) -> f32 {
    f32::from_le_bytes([bytes[off], bytes[off + 1], bytes[off + 2], bytes[off + 3]])
}

/// Validates header + CRC32 and migrates older schemas (`v1 -> v2`).
pub fn decode_and_migrate(bytes: &[u8]) -> Result<SaveRecordV2, i32> {
    if bytes.len() < SAVE_HEADER_LEN || &bytes[0..4] != SAVE_MAGIC {
        return Err(IR_STATUS_CORRUPT_DATA);
    }
    let schema = read_u32(bytes, 4);
    let payload_len = read_u32(bytes, 8) as usize;
    let stored_crc = read_u32(bytes, 12);

    if SAVE_HEADER_LEN.checked_add(payload_len) != Some(bytes.len()) {
        return Err(IR_STATUS_CORRUPT_DATA);
    }
    let payload = &bytes[SAVE_HEADER_LEN..];
    if crc32_ieee(payload) != stored_crc {
        return Err(IR_STATUS_CORRUPT_DATA);
    }

    match schema {
        SAVE_SCHEMA_V1 => {
            if payload.len() != SAVE_V1_PAYLOAD_LEN {
                return Err(IR_STATUS_CORRUPT_DATA);
            }
            Ok(SaveRecordV2 {
                world_seed: read_u64(payload, 0),
                slot_id: read_u32(payload, 8),
                pos_x: read_f32(payload, 12),
                pos_y: read_f32(payload, 16),
                pos_z: read_f32(payload, 20),
                health: read_f32(payload, 24),
                stamina: read_f32(payload, 28),
                playtime_sec: read_f32(payload, 32),
                // Defaults introduced in schema v2
                oxygen: 100.0,
                temperature_c: 20.0,
                body_id: 1,
                flags: 0,
            })
        }
        SAVE_SCHEMA_V2 => {
            if payload.len() != SAVE_V2_PAYLOAD_LEN {
                return Err(IR_STATUS_CORRUPT_DATA);
            }
            Ok(SaveRecordV2 {
                world_seed: read_u64(payload, 0),
                slot_id: read_u32(payload, 8),
                pos_x: read_f32(payload, 12),
                pos_y: read_f32(payload, 16),
                pos_z: read_f32(payload, 20),
                health: read_f32(payload, 24),
                stamina: read_f32(payload, 28),
                playtime_sec: read_f32(payload, 32),
                oxygen: read_f32(payload, 36),
                temperature_c: read_f32(payload, 40),
                body_id: read_u32(payload, 44),
                flags: read_u32(payload, 48),
            })
        }
        _ => Err(IR_STATUS_UNSUPPORTED_VERSION),
    }
}

fn companion_path(path: &Path, ext_suffix: &str) -> PathBuf {
    let mut s = path.as_os_str().to_os_string();
    s.push(ext_suffix);
    PathBuf::from(s)
}

/// Atomically writes `rec` to `path`, keeping the previous valid save as `<path>.bak`.
pub fn write_save_atomic(path: &Path, rec: &SaveRecordV2) -> Result<(), i32> {
    if rec.slot_id >= MAX_SAVE_SLOTS {
        return Err(IR_STATUS_INVALID_ARG);
    }
    if let Some(parent) = path.parent() {
        if !parent.as_os_str().is_empty() {
            fs::create_dir_all(parent).map_err(|_| IR_STATUS_IO_ERROR)?;
        }
    }
    let tmp_path = companion_path(path, ".tmp");
    let bak_path = companion_path(path, ".bak");
    let data = encode_v2(rec);

    {
        let mut f = File::create(&tmp_path).map_err(|_| IR_STATUS_IO_ERROR)?;
        f.write_all(&data).map_err(|_| IR_STATUS_IO_ERROR)?;
        f.sync_all().map_err(|_| IR_STATUS_IO_ERROR)?;
    }

    // Only back up the existing primary if it exists and is readable/valid.
    if path.exists() {
        if let Ok(existing) = read_file_bytes(path) {
            if decode_and_migrate(&existing).is_ok() {
                let _ = fs::copy(path, &bak_path);
            }
        }
    }

    fs::rename(&tmp_path, path).map_err(|_| IR_STATUS_IO_ERROR)?;
    Ok(())
}

fn read_file_bytes(path: &Path) -> Result<Vec<u8>, i32> {
    let mut f = File::open(path).map_err(|_| IR_STATUS_IO_ERROR)?;
    let mut buf = Vec::new();
    f.read_to_end(&mut buf).map_err(|_| IR_STATUS_IO_ERROR)?;
    Ok(buf)
}

/// Reads a save file, falling back to `<path>.bak` if primary is missing/corrupt.
/// Never deletes the corrupt primary file.
pub fn read_save_with_backup(path: &Path) -> Result<(SaveRecordV2, bool), i32> {
    let primary_err = match read_file_bytes(path) {
        Ok(bytes) => match decode_and_migrate(&bytes) {
            Ok(rec) => return Ok((rec, false)),
            Err(e) => e,
        },
        Err(e) => e,
    };

    let bak_path = companion_path(path, ".bak");
    if bak_path.exists() {
        let bytes = read_file_bytes(&bak_path)?;
        let rec = decode_and_migrate(&bytes)?;
        return Ok((rec, true));
    }

    Err(primary_err)
}

/// Convenience helper returning `IR_STATUS_OK` when `slot_id` is valid.
pub fn slot_status_ok(slot_id: u32) -> bool {
    slot_id < MAX_SAVE_SLOTS
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::time::{SystemTime, UNIX_EPOCH};

    fn unique_tmp_dir(label: &str) -> PathBuf {
        let nanos = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        std::env::temp_dir().join(format!(
            "ir_save_test_{}_{}_{}",
            label,
            std::process::id(),
            nanos
        ))
    }

    #[test]
    fn crc32_matches_standard_vector() {
        assert_eq!(crc32_ieee(b"123456789"), 0xCBF4_3926);
    }

    #[test]
    fn round_trip_v2_and_backup_recovery() {
        let dir = unique_tmp_dir("roundtrip");
        let save_path = dir.join("slot0.irsv");

        let mut rec1 = SaveRecordV2::default_new_game(424242, 0);
        rec1.pos_x = 12.5;
        rec1.pos_y = 3.25;
        rec1.pos_z = -44.0;
        rec1.playtime_sec = 10.0;
        write_save_atomic(&save_path, &rec1).unwrap();

        let (loaded1, used_bak1) = read_save_with_backup(&save_path).unwrap();
        assert!(!used_bak1);
        assert_eq!(loaded1, rec1);

        // Second write creates .bak containing rec1.
        let mut rec2 = rec1;
        rec2.pos_x = 99.0;
        rec2.flags = 0b101;
        rec2.playtime_sec = 55.5;
        write_save_atomic(&save_path, &rec2).unwrap();

        let (loaded2, used_bak2) = read_save_with_backup(&save_path).unwrap();
        assert!(!used_bak2);
        assert_eq!(loaded2, rec2);

        // Corrupt primary save: must NOT delete it, must recover rec1 from .bak!
        let corrupt = b"BAD_CORRUPT_DATA_BYTES";
        fs::write(&save_path, corrupt).unwrap();
        let (recovered, used_bak3) = read_save_with_backup(&save_path).unwrap();
        assert!(used_bak3);
        assert_eq!(recovered, rec1);
        assert!(save_path.exists(), "corrupt primary must never be deleted");
        assert_eq!(fs::read(&save_path).unwrap(), corrupt);

        let _ = fs::remove_dir_all(&dir);
    }

    #[test]
    fn v1_migrates_cleanly_to_v2() {
        let mut old = SaveRecordV2::default_new_game(777, 1);
        old.pos_x = 5.0;
        old.health = 82.0;
        old.stamina = 64.0;
        let bytes_v1 = encode_v1(&old);
        let migrated = decode_and_migrate(&bytes_v1).unwrap();
        assert_eq!(migrated.world_seed, 777);
        assert_eq!(migrated.slot_id, 1);
        assert_eq!(migrated.pos_x, 5.0);
        assert_eq!(migrated.health, 82.0);
        assert_eq!(migrated.stamina, 64.0);
        assert_eq!(migrated.oxygen, 100.0);
        assert_eq!(migrated.temperature_c, 20.0);
        assert_eq!(migrated.body_id, 1);
        assert_eq!(migrated.flags, 0);
    }

    #[test]
    fn rejects_tampered_checksum_and_future_schema() {
        let rec = SaveRecordV2::default_new_game(123, 0);
        let mut bytes = encode_v2(&rec);
        bytes[20] ^= 0xFF;
        assert_eq!(decode_and_migrate(&bytes), Err(IR_STATUS_CORRUPT_DATA));

        let mut future = wrap_header(99, &[1, 2, 3, 4]);
        assert_eq!(
            decode_and_migrate(&future),
            Err(IR_STATUS_UNSUPPORTED_VERSION)
        );
        future[0] = b'X';
        assert_eq!(decode_and_migrate(&future), Err(IR_STATUS_CORRUPT_DATA));
    }

    #[test]
    fn invalid_slot_rejected() {
        let dir = unique_tmp_dir("slot");
        let rec = SaveRecordV2::default_new_game(1, 3);
        assert_eq!(
            write_save_atomic(&dir.join("slot3.irsv"), &rec),
            Err(IR_STATUS_INVALID_ARG)
        );
        let _ = fs::remove_dir_all(&dir);
    }

    #[test]
    fn v1_fixture_on_disk_loads_and_migrates() {
        let fixture =
            Path::new(env!("CARGO_MANIFEST_DIR")).join("../tests/save_fixtures/slot0_v1.irsv");
        let bytes = fs::read(&fixture).expect("tests/save_fixtures/slot0_v1.irsv must exist");
        let rec = decode_and_migrate(&bytes).unwrap();
        assert_eq!(rec.world_seed, 20261229);
        assert_eq!(rec.slot_id, 0);
        assert_eq!(rec.health, 100.0);
        assert_eq!(rec.oxygen, 100.0);
        assert_eq!(rec.body_id, 1);
    }
}
