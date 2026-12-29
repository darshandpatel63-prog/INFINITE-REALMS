//! Authoritative Silent Relay mission rules and Aster solar trajectory (G3).

/// Plain C-compatible Silent Relay mission status snapshot.
#[repr(C)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MissionStatus {
    /// 0 = Briefing (talk Mira), 1 = Scan 3 Markers, 2 = Repair 2 Cores,
    /// 3 = Transmit Signal at Relay Dish, 4 = Complete.
    pub stage: u32,
    pub scanned_count: u32,
    pub repaired_count: u32,
    pub transmitted: u8,
    pub can_transmit: u8,
    pub complete: u8,
    pub _pad: u8,
    pub xp_reward: u32,
    pub alloy_reward: u32,
}

/// Evaluates the exact Silent Relay mission stage from persisted bitmasks.
pub fn eval_silent_relay(
    briefed: bool,
    scanned_mask: u32,
    repaired_mask: u32,
    transmitted: bool,
) -> MissionStatus {
    let scanned_count = (scanned_mask & 0b111).count_ones();
    let repaired_count = (repaired_mask & 0b11).count_ones();
    let can_transmit = briefed && scanned_count == 3 && repaired_count == 2;
    let complete = can_transmit && transmitted;

    let stage = if complete {
        4
    } else if can_transmit {
        3
    } else if briefed && scanned_count == 3 {
        2
    } else if briefed {
        1
    } else {
        0
    };

    MissionStatus {
        stage,
        scanned_count,
        repaired_count,
        transmitted: if complete { 1 } else { 0 },
        can_transmit: if can_transmit && !complete { 1 } else { 0 },
        complete: if complete { 1 } else { 0 },
        _pad: 0,
        xp_reward: if complete { 250 } else { 0 },
        alloy_reward: if complete { 4 } else { 0 },
    }
}

/// Deterministic Aster sun unit vector for normalized day time in `[0, 1)`.
/// `0.0` = dawn, `0.25` = noon, `0.50` = sunset, `0.75` = midnight.
pub fn day_sun_dir(day_time_norm: f32) -> [f32; 3] {
    let t = day_time_norm.rem_euclid(1.0);
    let angle = t * std::f32::consts::TAU;
    let sx = angle.cos() * 0.72;
    let sy = angle.sin() * 0.82;
    let sz = -0.58;
    let len = (sx * sx + sy * sy + sz * sz).sqrt().max(1e-5);
    [sx / len, sy / len, sz / len]
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn silent_relay_progresses_through_all_stages() {
        let s0 = eval_silent_relay(false, 0, 0, false);
        assert_eq!(s0.stage, 0);
        assert_eq!(s0.complete, 0);

        let s1 = eval_silent_relay(true, 0b010, 0, false);
        assert_eq!(s1.stage, 1);
        assert_eq!(s1.scanned_count, 1);

        let s2 = eval_silent_relay(true, 0b111, 0b01, false);
        assert_eq!(s2.stage, 2);
        assert_eq!(s2.repaired_count, 1);
        assert_eq!(s2.can_transmit, 0);

        let s3 = eval_silent_relay(true, 0b111, 0b11, false);
        assert_eq!(s3.stage, 3);
        assert_eq!(s3.can_transmit, 1);

        let s4 = eval_silent_relay(true, 0b111, 0b11, true);
        assert_eq!(s4.stage, 4);
        assert_eq!(s4.complete, 1);
        assert_eq!(s4.xp_reward, 250);
        assert_eq!(s4.alloy_reward, 4);
    }

    #[test]
    fn cannot_skip_objectives_to_complete() {
        let bogus = eval_silent_relay(true, 0b011, 0b11, true);
        assert_eq!(bogus.complete, 0);
        assert_eq!(bogus.stage, 1);
    }

    #[test]
    fn day_sun_dir_is_unit_length_and_cycles() {
        for i in 0..8 {
            let d = day_sun_dir(i as f32 / 8.0);
            let len = (d[0] * d[0] + d[1] * d[1] + d[2] * d[2]).sqrt();
            assert!((len - 1.0).abs() < 1e-4);
        }
        assert!(day_sun_dir(0.25)[1] > 0.6); // noon high above horizon
        assert!(day_sun_dir(0.75)[1] < -0.6); // midnight below horizon
    }
}
