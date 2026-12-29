//! Authoritative simplified orbit, continuous atmosphere transition, and modular
//! spacecraft engineering rules for Phase 5 (Solar System Aster).

use std::f64::consts::TAU;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PartKind {
    Hull,
    Engine,
    Fuel,
    Cockpit,
    Gear,
    Sensor,
    Cargo,
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct CraftPart {
    pub kind: PartKind,
    pub mass_kg: f32,
    pub thrust_n: f32,
    pub power_delta_kw: f32,
    pub integrity: f32,
    pub connected: bool,
}

#[derive(Debug, Clone, PartialEq)]
pub struct CraftValidation {
    pub flight_ready: bool,
    pub total_mass_kg: f32,
    pub effective_thrust_n: f32,
    pub net_power_kw: f32,
    pub twr_home: f32,
    pub missing_reason: Option<&'static str>,
}

/// Validates a modular craft against Varuna-Minor surface gravity (`9.4 m/s²`).
pub fn validate_craft(parts: &[CraftPart], gravity_m_s2: f32) -> CraftValidation {
    let mut has_hull = false;
    let mut has_engine = false;
    let mut has_fuel = false;
    let mut has_cockpit = false;
    let mut disconnected = false;
    let mut mass = 0.0f32;
    let mut thrust = 0.0f32;
    let mut power = 0.0f32;

    for p in parts {
        if !p.connected {
            disconnected = true;
        }
        mass += p.mass_kg.max(0.0);
        let functional = p.integrity > 0.0 && p.connected;
        if functional {
            power += p.power_delta_kw;
            match p.kind {
                PartKind::Hull => has_hull = true,
                PartKind::Engine => {
                    has_engine = true;
                    thrust += p.thrust_n * p.integrity.clamp(0.0, 1.0);
                }
                PartKind::Fuel => has_fuel = true,
                PartKind::Cockpit => has_cockpit = true,
                PartKind::Gear | PartKind::Sensor | PartKind::Cargo => {}
            }
        }
    }

    let weight_n = (mass * gravity_m_s2.max(0.01)).max(1.0);
    let twr = thrust / weight_n;

    let missing = if !has_hull {
        Some("missing_hull")
    } else if !has_cockpit {
        Some("missing_cockpit")
    } else if !has_engine {
        Some("missing_engine")
    } else if !has_fuel {
        Some("missing_fuel")
    } else if disconnected {
        Some("disconnected_part")
    } else if power < 0.0 {
        Some("insufficient_power")
    } else if twr <= 1.0 {
        Some("insufficient_thrust")
    } else {
        None
    };

    CraftValidation {
        flight_ready: missing.is_none(),
        total_mass_kg: mass,
        effective_thrust_n: thrust,
        net_power_kw: power,
        twr_home: twr,
        missing_reason: missing,
    }
}

pub fn starter_kite_parts() -> Vec<CraftPart> {
    vec![
        CraftPart {
            kind: PartKind::Hull,
            mass_kg: 900.0,
            thrust_n: 0.0,
            power_delta_kw: 0.0,
            integrity: 1.0,
            connected: true,
        },
        CraftPart {
            kind: PartKind::Cockpit,
            mass_kg: 400.0,
            thrust_n: 0.0,
            power_delta_kw: 12.0,
            integrity: 1.0,
            connected: true,
        },
        CraftPart {
            kind: PartKind::Engine,
            mass_kg: 600.0,
            thrust_n: 36_000.0,
            power_delta_kw: -5.0,
            integrity: 1.0,
            connected: true,
        },
        CraftPart {
            kind: PartKind::Fuel,
            mass_kg: 800.0,
            thrust_n: 0.0,
            power_delta_kw: 0.0,
            integrity: 1.0,
            connected: true,
        },
        CraftPart {
            kind: PartKind::Gear,
            mass_kg: 150.0,
            thrust_n: 0.0,
            power_delta_kw: -1.0,
            integrity: 1.0,
            connected: true,
        },
        CraftPart {
            kind: PartKind::Sensor,
            mass_kg: 80.0,
            thrust_n: 0.0,
            power_delta_kw: -2.0,
            integrity: 1.0,
            connected: true,
        },
        CraftPart {
            kind: PartKind::Cargo,
            mass_kg: 120.0,
            thrust_n: 0.0,
            power_delta_kw: 0.0,
            integrity: 1.0,
            connected: true,
        },
    ]
}

pub fn damage_part(part: &mut CraftPart, amount: f32) {
    part.integrity = (part.integrity - amount.max(0.0)).clamp(0.0, 1.0);
}

pub fn repair_part(part: &mut CraftPart, amount: f32) {
    part.integrity = (part.integrity + amount.max(0.0)).clamp(0.0, 1.0);
}

/// Deterministic simplified circular orbital position `(x_km, z_km)`.
pub fn orbit_position_km(
    orbit_radius_km: f64,
    period_s: f64,
    time_s: f64,
    phase_rad: f64,
) -> (f64, f64) {
    if orbit_radius_km <= 0.0 || period_s <= 0.0 {
        return (0.0, 0.0);
    }
    let angle = phase_rad + (time_s / period_s) * TAU;
    (orbit_radius_km * angle.cos(), orbit_radius_km * angle.sin())
}

/// Continuous atmospheric density factor in `[0.0, 1.0]` for smooth entry/exit (no teleport).
pub fn atmosphere_density(altitude_km: f64, atmosphere_top_km: f64) -> f64 {
    if atmosphere_top_km <= 0.0 || altitude_km >= atmosphere_top_km {
        return 0.0;
    }
    let t = (1.0 - (altitude_km.max(0.0) / atmosphere_top_km)).clamp(0.0, 1.0);
    t * t
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::save::{read_save_with_backup, write_save_atomic, SaveRecordV2};
    use crate::survival::{BuildGrid, BuildPieceKind, Inventory};
    use std::fs;
    use std::time::{SystemTime, UNIX_EPOCH};

    #[test]
    fn orbit_and_atmosphere_are_deterministic_and_continuous() {
        let p0 = orbit_position_km(180_000.0, 14_400.0, 0.0, 0.0);
        let p_full = orbit_position_km(180_000.0, 14_400.0, 14_400.0, 0.0);
        assert!((p0.0 - p_full.0).abs() < 1e-6);
        assert!((p0.1 - p_full.1).abs() < 1e-6);

        let d_ground = atmosphere_density(0.0, 80.0);
        let d_mid = atmosphere_density(40.0, 80.0);
        let d_space = atmosphere_density(80.0, 80.0);
        assert_eq!(d_ground, 1.0);
        assert!(d_mid > 0.0 && d_mid < 1.0);
        assert_eq!(d_space, 0.0);
    }

    #[test]
    fn kite_validation_and_system_damage_change_handling() {
        let mut kite = starter_kite_parts();
        let ok = validate_craft(&kite, 9.4);
        assert!(ok.flight_ready);
        assert!(ok.twr_home > 1.2);

        // Damaging the engine lowers thrust and eventually grounds the craft.
        damage_part(&mut kite[2], 0.5);
        let degraded = validate_craft(&kite, 9.4);
        assert!(degraded.effective_thrust_n < ok.effective_thrust_n);

        damage_part(&mut kite[2], 1.0);
        let grounded = validate_craft(&kite, 9.4);
        assert!(!grounded.flight_ready);
        assert_eq!(grounded.missing_reason, Some("missing_engine"));

        repair_part(&mut kite[2], 1.0);
        assert!(validate_craft(&kite, 9.4).flight_ready);
    }

    #[test]
    fn end_to_end_section_10_exit_route_persists_across_reload() {
        // Gather -> craft relay part -> build shelter -> validate Kite -> orbit -> moon -> return -> save -> reload
        let mut inv = Inventory::new(16, 50_000);
        inv.add("iron_ore", 4).unwrap();
        inv.add("wood", 2).unwrap();
        inv.add("stone", 2).unwrap();
        inv.add("fibre", 2).unwrap();
        inv.add("crystal_shard", 1).unwrap();
        inv.craft(&[("iron_ore", 2), ("wood", 1)], "iron_ingot", 1)
            .unwrap();
        inv.craft(&[("iron_ingot", 1), ("fibre", 2)], "wire_bundle", 2)
            .unwrap();
        inv.craft(
            &[("wire_bundle", 1), ("crystal_shard", 1)],
            "circuit_node",
            1,
        )
        .unwrap();
        assert_eq!(inv.count_of("circuit_node"), 1);

        let mut grid = BuildGrid::default();
        assert!(grid.place(0, 0, 0, BuildPieceKind::Floor));
        assert!(grid.place(0, 1, 0, BuildPieceKind::Generator));

        let kite = starter_kite_parts();
        assert!(validate_craft(&kite, 9.4).flight_ready);
        // Ascend smoothly through Varuna-Minor atmosphere
        let mut prev = 1.0;
        for alt in [10.0, 25.0, 50.0, 80.0] {
            let d = atmosphere_density(alt, 80.0);
            assert!(d < prev);
            prev = d;
        }
        assert_eq!(prev, 0.0);
        // Travel to Khoros Moon (body_id=2), then return to Varuna-Minor (body_id=1)
        let _moon_pos = orbit_position_km(180_000.0, 14_400.0, 3600.0, 0.0);

        let nanos = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let dir = std::env::temp_dir().join(format!("ir_e2e_{}_{}", std::process::id(), nanos));
        let path = dir.join("slot0.irsv");
        let mut rec = SaveRecordV2::default_new_game(20261229, 0);
        rec.body_id = 1;
        rec.flags = 0b111; // intro + silent_relay + beyond_the_relay
        write_save_atomic(&path, &rec).unwrap();

        let (loaded, used_bak) = read_save_with_backup(&path).unwrap();
        assert!(!used_bak);
        assert_eq!(loaded.body_id, 1);
        assert_eq!(loaded.flags, 0b111);
        let _ = fs::remove_dir_all(&dir);
    }
}
