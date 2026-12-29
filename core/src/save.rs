//! Versioned, checksummed, atomic save system with v1->v2->v3 migration and backup recovery.
//!
//! Format (`IRSV`, little-endian):
//! - bytes 0..4:   magic `b"IRSV"`
//! - bytes 4..8:   `schema_version` (`u32`, current = 3)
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
pub const SAVE_SCHEMA_V3: u32 = 3;
pub const SAVE_CURRENT_SCHEMA: u32 = SAVE_SCHEMA_V3;
pub const SAVE_V1_PAYLOAD_LEN: usize = 36;
pub const SAVE_V2_PAYLOAD_LEN: usize = 52;
pub const SAVE_V3_PAYLOAD_LEN: usize = 104;
pub const MAX_SAVE_SLOTS: u32 = 3;

/// Plain C-compatible V2 save record (52 bytes serialized). Kept for backward ABI compatibility.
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

/// Plain C-compatible V3 save record (104 bytes serialized) supporting G2 + G3 persistence.
#[repr(C)]
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct SaveRecordV3 {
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
    // Added in v3 (G2 + G3):
    pub mission_stage: u32,
    pub mission_briefed: u32,
    pub scanned_mask: u32,
    pub repaired_mask: u32,
    pub transmitted: u32,
    pub collected_mask: u32,
    pub xp: u32,
    pub alloy_plates: u32,
    pub crystal_shards: u32,
    pub iron_ore: u32,
    pub day_time_norm: f32,
    pub quality_level: u32,
    pub cam_first_person: u32,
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
            body_id: 1,
            flags: 0,
        }
    }

    pub fn to_v3(self) -> SaveRecordV3 {
        SaveRecordV3 {
            world_seed: self.world_seed,
            slot_id: self.slot_id,
            pos_x: self.pos_x,
            pos_y: self.pos_y,
            pos_z: self.pos_z,
            health: self.health,
            stamina: self.stamina,
            playtime_sec: self.playtime_sec,
            oxygen: self.oxygen,
            temperature_c: self.temperature_c,
            body_id: self.body_id,
            flags: self.flags,
            mission_stage: 0,
            mission_briefed: 0,
            scanned_mask: 0,
            repaired_mask: 0,
            transmitted: 0,
            collected_mask: 0,
            xp: 0,
            alloy_plates: 0,
            crystal_shards: 0,
            iron_ore: 0,
            day_time_norm: 0.20,
            quality_level: 2,
            cam_first_person: 0,
        }
    }
}

impl SaveRecordV3 {
    pub fn to_v2(self) -> SaveRecordV2 {
        SaveRecordV2 {
            world_seed: self.world_seed,
            slot_id: self.slot_id,
            pos_x: self.pos_x,
            pos_y: self.pos_y,
            pos_z: self.pos_z,
            health: self.health,
            stamina: self.stamina,
            playtime_sec: self.playtime_sec,
            oxygen: self.oxygen,
            temperature_c: self.temperature_c,
            body_id: self.body_id,
            flags: self.flags,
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

pub fn encode_v3(rec: &SaveRecordV3) -> Vec<u8> {
    let mut payload = Vec::with_capacity(SAVE_V3_PAYLOAD_LEN);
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
    payload.extend_from_slice(&rec.mission_stage.to_le_bytes());
    payload.extend_from_slice(&rec.mission_briefed.to_le_bytes());
    payload.extend_from_slice(&rec.scanned_mask.to_le_bytes());
    payload.extend_from_slice(&rec.repaired_mask.to_le_bytes());
    payload.extend_from_slice(&rec.transmitted.to_le_bytes());
    payload.extend_from_slice(&rec.collected_mask.to_le_bytes());
    payload.extend_from_slice(&rec.xp.to_le_bytes());
    payload.extend_from_slice(&rec.alloy_plates.to_le_bytes());
    payload.extend_from_slice(&rec.crystal_shards.to_le_bytes());
    payload.extend_from_slice(&rec.iron_ore.to_le_bytes());
    payload.extend_from_slice(&rec.day_time_norm.to_le_bytes());
    payload.extend_from_slice(&rec.quality_level.to_le_bytes());
    payload.extend_from_slice(&rec.cam_first_person.to_le_bytes());
    debug_assert_eq!(payload.len(), SAVE_V3_PAYLOAD_LEN);
    wrap_header(SAVE_SCHEMA_V3, &payload)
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

/// Validates header + CRC32 and migrates older schemas (`v1 -> v3`, `v2 -> v3`).
pub fn decode_and_migrate_v3(bytes: &[u8]) -> Result<SaveRecordV3, i32> {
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
                oxygen: 100.0,
                temperature_c: 20.0,
                body_id: 1,
                flags: 0,
            }
            .to_v3())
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
            }
            .to_v3())
        }
        SAVE_SCHEMA_V3 => {
            if payload.len() != SAVE_V3_PAYLOAD_LEN {
                return Err(IR_STATUS_CORRUPT_DATA);
            }
            Ok(SaveRecordV3 {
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
                mission_stage: read_u32(payload, 52),
                mission_briefed: read_u32(payload, 56),
                scanned_mask: read_u32(payload, 60),
                repaired_mask: read_u32(payload, 64),
                transmitted: read_u32(payload, 68),
                collected_mask: read_u32(payload, 72),
                xp: read_u32(payload, 76),
                alloy_plates: read_u32(payload, 80),
                crystal_shards: read_u32(payload, 84),
                iron_ore: read_u32(payload, 88),
                day_time_norm: read_f32(payload, 92),
                quality_level: read_u32(payload, 96),
                cam_first_person: read_u32(payload, 100),
            })
        }
        _ => Err(IR_STATUS_UNSUPPORTED_VERSION),
    }
}

/// Backward-compatible v2 decoder (delegates to v3 migrator).
pub fn decode_and_migrate(bytes: &[u8]) -> Result<SaveRecordV2, i32> {
    decode_and_migrate_v3(bytes).map(|r| r.to_v2())
}

fn companion_path(path: &Path, ext_suffix: &str) -> PathBuf {
    let mut s = path.as_os_str().to_os_string();
    s.push(ext_suffix);
    PathBuf::from(s)
}

fn write_encoded_atomic(path: &Path, data: &[u8]) -> Result<(), i32> {
    if let Some(parent) = path.parent() {
        if !parent.as_os_str().is_empty() {
            fs::create_dir_all(parent).map_err(|_| IR_STATUS_IO_ERROR)?;
        }
    }
    let tmp_path = companion_path(path, ".tmp");
    let bak_path = companion_path(path, ".bak");

    {
        let mut f = File::create(&tmp_path).map_err(|_| IR_STATUS_IO_ERROR)?;
        f.write_all(data).map_err(|_| IR_STATUS_IO_ERROR)?;
        f.sync_all().map_err(|_| IR_STATUS_IO_ERROR)?;
    }

    if path.exists() {
        if let Ok(existing) = read_file_bytes(path) {
            if decode_and_migrate_v3(&existing).is_ok() {
                let _ = fs::copy(path, &bak_path);
            }
        }
    }

    fs::rename(&tmp_path, path).map_err(|_| IR_STATUS_IO_ERROR)?;
    Ok(())
}

pub fn write_save_atomic(path: &Path, rec: &SaveRecordV2) -> Result<(), i32> {
    if rec.slot_id >= MAX_SAVE_SLOTS {
        return Err(IR_STATUS_INVALID_ARG);
    }
    write_encoded_atomic(path, &encode_v2(rec))
}

pub fn write_save_v3_atomic(path: &Path, rec: &SaveRecordV3) -> Result<(), i32> {
    if rec.slot_id >= MAX_SAVE_SLOTS {
        return Err(IR_STATUS_INVALID_ARG);
    }
    write_encoded_atomic(path, &encode_v3(rec))
}

fn read_file_bytes(path: &Path) -> Result<Vec<u8>, i32> {
    let mut f = File::open(path).map_err(|_| IR_STATUS_IO_ERROR)?;
    let mut buf = Vec::new();
    f.read_to_end(&mut buf).map_err(|_| IR_STATUS_IO_ERROR)?;
    Ok(buf)
}

pub fn read_save_v3_with_backup(path: &Path) -> Result<(SaveRecordV3, bool), i32> {
    let primary_err = match read_file_bytes(path) {
        Ok(bytes) => match decode_and_migrate_v3(&bytes) {
            Ok(rec) => return Ok((rec, false)),
            Err(e) => e,
        },
        Err(e) => e,
    };

    let bak_path = companion_path(path, ".bak");
    if bak_path.exists() {
        let bytes = read_file_bytes(&bak_path)?;
        let rec = decode_and_migrate_v3(&bytes)?;
        return Ok((rec, true));
    }

    Err(primary_err)
}

pub fn read_save_with_backup(path: &Path) -> Result<(SaveRecordV2, bool), i32> {
    read_save_v3_with_backup(path).map(|(rec, used)| (rec.to_v2(), used))
}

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
        let dir = unique_tmp_dir("roundtrip_v2");
        let save_path = dir.join("slot0.irsv");

        let mut rec = SaveRecordV2::default_new_game(999, 0);
        rec.pos_x = 12.5;
        rec.health = 88.0;
        write_save_atomic(&save_path, &rec).unwrap();

        let mut rec2 = rec;
        rec2.pos_x = 42.0;
        write_save_atomic(&save_path, &rec2).unwrap();

        let (loaded, used_bak) = read_save_with_backup(&save_path).unwrap();
        assert!(!used_bak);
        assert_eq!(loaded, rec2);

        let mut raw = fs::read(&save_path).unwrap();
        let last = raw.len() - 1;
        raw[last] ^= 0xFF;
        fs::write(&save_path, &raw).unwrap();

        let (recovered, used_bak2) = read_save_with_backup(&save_path).unwrap();
        assert!(used_bak2);
        assert_eq!(recovered, rec);
        assert!(save_path.exists());
        let _ = fs::remove_dir_all(&dir);
    }

    #[test]
    fn round_trip_v3_and_backup_recovery() {
        let dir = unique_tmp_dir("roundtrip_v3");
        let save_path = dir.join("slot0_v3.irsv");

        let mut rec = SaveRecordV2::default_new_game(20261229, 0).to_v3();
        rec.mission_briefed = 1;
        rec.scanned_mask = 0b011;
        rec.crystal_shards = 2;
        rec.day_time_norm = 0.44;
        write_save_v3_atomic(&save_path, &rec).unwrap();

        let mut rec2 = rec;
        rec2.scanned_mask = 0b111;
        rec2.repaired_mask = 0b11;
        rec2.transmitted = 1;
        rec2.mission_stage = 4;
        rec2.xp = 250;
        rec2.alloy_plates = 4;
        write_save_v3_atomic(&save_path, &rec2).unwrap();

        let (loaded, used_bak) = read_save_v3_with_backup(&save_path).unwrap();
        assert!(!used_bak);
        assert_eq!(loaded, rec2);

        let mut raw = fs::read(&save_path).unwrap();
        raw[SAVE_HEADER_LEN + 4] ^= 0xAA;
        fs::write(&save_path, &raw).unwrap();

        let (recovered, used_bak2) = read_save_v3_with_backup(&save_path).unwrap();
        assert!(used_bak2);
        assert_eq!(recovered, rec);
        let _ = fs::remove_dir_all(&dir);
    }

    #[test]
    fn v1_migrates_cleanly_to_v2() {
        let rec = SaveRecordV2::default_new_game(77, 1);
        let v1_bytes = encode_v1(&rec);
        let migrated = decode_and_migrate(&v1_bytes).unwrap();
        assert_eq!(migrated.world_seed, 77);
        assert_eq!(migrated.slot_id, 1);
        assert_eq!(migrated.oxygen, 100.0);
        assert_eq!(migrated.body_id, 1);
    }

    #[test]
    fn v2_migrates_cleanly_to_v3() {
        let mut rec = SaveRecordV2::default_new_game(55, 0);
        rec.oxygen = 76.0;
        let v2_bytes = encode_v2(&rec);
        let migrated = decode_and_migrate_v3(&v2_bytes).unwrap();
        assert_eq!(migrated.world_seed, 55);
        assert_eq!(migrated.oxygen, 76.0);
        assert_eq!(migrated.mission_stage, 0);
        assert_eq!(migrated.xp, 0);
        assert_eq!(migrated.quality_level, 2);
    }

    #[test]
    fn v1_fixture_on_disk_loads_and_migrates() {
        let fixture = Path::new(env!("CARGO_MANIFEST_DIR"))
            .parent()
            .unwrap()
            .join("tests/save_fixtures/slot0_v1.irsv");
        let bytes = fs::read(&fixture).expect("fixture must exist");
        let migrated = decode_and_migrate_v3(&bytes).unwrap();
        assert_eq!(migrated.world_seed, 20261229);
        assert_eq!(migrated.oxygen, 100.0);
        assert_eq!(migrated.mission_stage, 0);
    }

    #[test]
    fn invalid_slot_rejected() {
        let dir = unique_tmp_dir("invalid_slot");
        let rec = SaveRecordV2::default_new_game(1, MAX_SAVE_SLOTS);
        assert_eq!(
            write_save_atomic(&dir.join("bad.irsv"), &rec),
            Err(IR_STATUS_INVALID_ARG)
        );
        let _ = fs::remove_dir_all(&dir);
    }

    #[test]
    fn rejects_tampered_checksum_and_future_schema() {
        let rec = SaveRecordV2::default_new_game(42, 0).to_v3();
        let mut bytes = encode_v3(&rec);
        bytes[SAVE_HEADER_LEN] ^= 0x01;
        assert_eq!(decode_and_migrate_v3(&bytes), Err(IR_STATUS_CORRUPT_DATA));

        let future = wrap_header(99, b"abcd");
        assert_eq!(
            decode_and_migrate_v3(&future),
            Err(IR_STATUS_UNSUPPORTED_VERSION)
        );
    }
}
