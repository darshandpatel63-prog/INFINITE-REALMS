//! Deterministic chunk streaming window and floating-origin coordinate management.

use crate::chunk_seed;

pub const DEFAULT_CHUNK_SIZE_M: f64 = 64.0;
pub const DEFAULT_STREAM_RADIUS: i32 = 3;
pub const DEFAULT_ORIGIN_SHIFT_THRESHOLD_M: f64 = 512.0;

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct ChunkCoord {
    pub x: i32,
    pub z: i32,
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct FloatingOrigin {
    pub origin_x: f64,
    pub origin_z: f64,
    pub threshold_m: f64,
}

impl FloatingOrigin {
    pub const fn new(threshold_m: f64) -> Self {
        Self {
            origin_x: 0.0,
            origin_z: 0.0,
            threshold_m,
        }
    }

    /// Returns `(new_local_x, new_local_z, shifted)` keeping local coordinates bounded.
    pub fn update(&mut self, local_x: f64, local_z: f64) -> (f64, f64, bool) {
        if local_x.abs() <= self.threshold_m && local_z.abs() <= self.threshold_m {
            return (local_x, local_z, false);
        }
        self.origin_x += local_x;
        self.origin_z += local_z;
        (0.0, 0.0, true)
    }

    pub fn to_world(&self, local_x: f64, local_z: f64) -> (f64, f64) {
        (self.origin_x + local_x, self.origin_z + local_z)
    }
}

pub fn world_to_chunk(world_x: f64, world_z: f64, chunk_size_m: f64) -> ChunkCoord {
    ChunkCoord {
        x: (world_x / chunk_size_m).floor() as i32,
        z: (world_z / chunk_size_m).floor() as i32,
    }
}

/// Returns all chunk coordinates and deterministic seeds inside the square ring `[-radius, +radius]`.
pub fn desired_chunks(world_seed: u64, center: ChunkCoord, radius: i32) -> Vec<(ChunkCoord, u64)> {
    let r = radius.max(0);
    let side = (2 * r + 1) as usize;
    let mut out = Vec::with_capacity(side * side);
    for dz in -r..=r {
        for dx in -r..=r {
            let c = ChunkCoord {
                x: center.x + dx,
                z: center.z + dz,
            };
            out.push((c, chunk_seed(world_seed, c.x, c.z)));
        }
    }
    out
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::collections::BTreeMap;

    #[test]
    fn floating_origin_preserves_world_position_at_large_coordinates() {
        let mut fo = FloatingOrigin::new(512.0);
        let (lx, lz, shifted1) = fo.update(200.0, -100.0);
        assert!(!shifted1);
        assert_eq!((lx, lz), (200.0, -100.0));

        // Walk 100 km in steps of 600 m; double-precision world coordinate stays exact.
        let mut cur_x = lx;
        let mut cur_z = lz;
        let mut shifts = 0u32;
        for _ in 0..200 {
            cur_x += 600.0;
            cur_z -= 300.0;
            let (nx, nz, s) = fo.update(cur_x, cur_z);
            cur_x = nx;
            cur_z = nz;
            if s {
                shifts += 1;
            }
            assert!(cur_x.abs() <= 512.0 && cur_z.abs() <= 512.0);
        }
        assert_eq!(shifts, 200);
        let (wx, wz) = fo.to_world(cur_x, cur_z);
        assert!((wx - (200.0 + 200.0 * 600.0)).abs() < 1e-6);
        assert!((wz - (-100.0 - 200.0 * 300.0)).abs() < 1e-6);
    }

    #[test]
    fn chunk_ring_is_deterministic_and_bounded_under_10k_step_churn() {
        let seed = 0xCAFE_BABE_1234_5678u64;
        let radius = 3;
        let expected_count = ((2 * radius + 1) * (2 * radius + 1)) as usize;
        let mut active: BTreeMap<ChunkCoord, u64> = BTreeMap::new();
        let mut fo = FloatingOrigin::new(512.0);
        let mut lx = 0.0;
        let mut lz = 0.0;

        // Equivalent to >10 minutes of continuous movement across chunk boundaries.
        for step in 0..10_000u64 {
            lx += 48.0;
            lz += if step % 3 == 0 { -32.0 } else { 16.0 };
            let (nx, nz, _) = fo.update(lx, lz);
            lx = nx;
            lz = nz;
            let (wx, wz) = fo.to_world(lx, lz);
            let center = world_to_chunk(wx, wz, DEFAULT_CHUNK_SIZE_M);
            let want = desired_chunks(seed, center, radius);
            assert_eq!(want.len(), expected_count);

            let want_map: BTreeMap<ChunkCoord, u64> = want.into_iter().collect();
            active.retain(|k, _| want_map.contains_key(k));
            for (k, v) in want_map {
                active.entry(k).or_insert(v);
            }
            assert_eq!(active.len(), expected_count);
        }

        // Same seed always produces identical chunk seed.
        let c = ChunkCoord { x: 100, z: -42 };
        let s1 = desired_chunks(seed, c, 0)[0].1;
        let s2 = desired_chunks(seed, c, 0)[0].1;
        assert_eq!(s1, s2);
    }
}
