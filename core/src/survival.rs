//! Authoritative survival systems for Phase 3:
//! - Inventory with stacks and weight limits (Task 3.1, property-tested)
//! - Gathering node respawn rules (Task 3.2)
//! - Crafting execution invariants (Task 3.3)
//! - Survival vitals: health, stamina, oxygen, temperature (Task 3.4)
//! - Grid building placement/removal (Task 3.5)
//! - Farming growth surviving reload (Task 3.6)

use std::collections::BTreeMap;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ItemError {
    ZeroQuantity,
    Overweight,
    FullInventory,
    InsufficientItems,
}

#[derive(Debug, Clone)]
pub struct Inventory {
    max_weight_g: u64,
    max_slots: usize,
    items: BTreeMap<String, u32>,
    item_weights_g: BTreeMap<String, u64>,
}

impl Inventory {
    pub fn new(max_slots: usize, max_weight_g: u64) -> Self {
        Self {
            max_slots,
            max_weight_g,
            items: BTreeMap::new(),
            item_weights_g: BTreeMap::new(),
        }
    }

    pub fn register_weight(&mut self, item_id: &str, weight_g: u64) {
        self.item_weights_g.insert(item_id.to_string(), weight_g);
    }

    pub fn total_weight_g(&self) -> u64 {
        self.items
            .iter()
            .map(|(k, &v)| self.item_weights_g.get(k).copied().unwrap_or(100) * (v as u64))
            .sum()
    }

    pub fn count_of(&self, item_id: &str) -> u32 {
        self.items.get(item_id).copied().unwrap_or(0)
    }

    pub fn total_items(&self) -> u64 {
        self.items.values().map(|&v| v as u64).sum()
    }

    pub fn add(&mut self, item_id: &str, qty: u32) -> Result<(), ItemError> {
        if qty == 0 {
            return Err(ItemError::ZeroQuantity);
        }
        let unit_w = self.item_weights_g.get(item_id).copied().unwrap_or(100);
        let add_w = unit_w.saturating_mul(qty as u64);
        if self.total_weight_g().saturating_add(add_w) > self.max_weight_g {
            return Err(ItemError::Overweight);
        }
        if !self.items.contains_key(item_id) && self.items.len() >= self.max_slots {
            return Err(ItemError::FullInventory);
        }
        let entry = self.items.entry(item_id.to_string()).or_insert(0);
        *entry = entry.checked_add(qty).ok_or(ItemError::Overweight)?;
        Ok(())
    }

    pub fn remove(&mut self, item_id: &str, qty: u32) -> Result<(), ItemError> {
        if qty == 0 {
            return Err(ItemError::ZeroQuantity);
        }
        let have = self.count_of(item_id);
        if have < qty {
            return Err(ItemError::InsufficientItems);
        }
        let left = have - qty;
        if left == 0 {
            self.items.remove(item_id);
        } else {
            self.items.insert(item_id.to_string(), left);
        }
        Ok(())
    }

    /// Atomic craft: verifies every ingredient before removing any, then adds output.
    /// Rolls back if adding output fails (no lost/duplicated items).
    pub fn craft(
        &mut self,
        inputs: &[(&str, u32)],
        output: &str,
        output_qty: u32,
    ) -> Result<(), ItemError> {
        for &(id, qty) in inputs {
            if self.count_of(id) < qty {
                return Err(ItemError::InsufficientItems);
            }
        }
        for &(id, qty) in inputs {
            self.remove(id, qty)?;
        }
        if let Err(err) = self.add(output, output_qty) {
            for &(id, qty) in inputs {
                let _ = self.add(id, qty);
            }
            return Err(err);
        }
        Ok(())
    }
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct ResourceNode {
    pub remaining: u32,
    pub max_yield: u32,
    pub respawn_timer_s: f32,
    pub respawn_duration_s: f32,
}

impl ResourceNode {
    pub fn harvest(&mut self, amount: u32) -> u32 {
        let taken = self.remaining.min(amount);
        self.remaining -= taken;
        if self.remaining == 0 && taken > 0 {
            self.respawn_timer_s = self.respawn_duration_s;
        }
        taken
    }

    pub fn tick(&mut self, dt_s: f32) {
        if self.remaining == 0 && self.respawn_timer_s > 0.0 {
            self.respawn_timer_s = (self.respawn_timer_s - dt_s.max(0.0)).max(0.0);
            if self.respawn_timer_s == 0.0 {
                self.remaining = self.max_yield;
            }
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct SurvivalVitals {
    pub health: f32,
    pub stamina: f32,
    pub oxygen: f32,
    pub temperature_c: f32,
}

impl SurvivalVitals {
    pub fn new() -> Self {
        Self {
            health: 100.0,
            stamina: 100.0,
            oxygen: 100.0,
            temperature_c: 20.0,
        }
    }

    /// Forgiving survival step: returns `true` when player must respawn at checkpoint.
    pub fn tick(&mut self, dt_s: f32, breathable: bool, ambient_c: f32) -> bool {
        let dt = dt_s.max(0.0);
        if breathable {
            self.oxygen = (self.oxygen + 20.0 * dt).min(100.0);
        } else {
            self.oxygen = (self.oxygen - 2.5 * dt).max(0.0);
        }
        self.temperature_c += (ambient_c - self.temperature_c) * (dt * 0.1).min(1.0);

        if self.oxygen <= 0.0 {
            self.health = (self.health - 5.0 * dt).max(0.0);
        } else if self.temperature_c < -15.0 || self.temperature_c > 55.0 {
            self.health = (self.health - 2.0 * dt).max(0.0);
        }
        self.health <= 0.0
    }
}

impl Default for SurvivalVitals {
    fn default() -> Self {
        Self::new()
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
pub enum BuildPieceKind {
    Floor,
    Wall,
    Door,
    Roof,
    Storage,
    Workbench,
    Generator,
}

#[derive(Debug, Default)]
pub struct BuildGrid {
    cells: BTreeMap<(i32, i32, i32), BuildPieceKind>,
}

impl BuildGrid {
    pub fn place(&mut self, x: i32, y: i32, z: i32, piece: BuildPieceKind) -> bool {
        if self.cells.contains_key(&(x, y, z)) {
            return false;
        }
        self.cells.insert((x, y, z), piece);
        true
    }

    pub fn remove(&mut self, x: i32, y: i32, z: i32) -> Option<BuildPieceKind> {
        self.cells.remove(&(x, y, z))
    }

    pub fn len(&self) -> usize {
        self.cells.len()
    }

    pub fn is_empty(&self) -> bool {
        self.cells.is_empty()
    }
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct CropPlot {
    pub tilled: bool,
    pub watered: bool,
    pub progress: f32,
    pub grow_duration_s: f32,
    pub planted_epoch_s: u64,
}

impl CropPlot {
    pub fn new(grow_duration_s: f32) -> Self {
        Self {
            tilled: false,
            watered: false,
            progress: 0.0,
            grow_duration_s: grow_duration_s.max(1.0),
            planted_epoch_s: 0,
        }
    }

    pub fn advance_from_reload(&mut self, now_epoch_s: u64) {
        if self.tilled
            && self.watered
            && self.planted_epoch_s > 0
            && now_epoch_s >= self.planted_epoch_s
        {
            let elapsed = (now_epoch_s - self.planted_epoch_s) as f32;
            self.progress = (elapsed / self.grow_duration_s).clamp(0.0, 1.0);
        }
    }

    pub fn is_ready(&self) -> bool {
        self.progress >= 1.0
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::rng::SplitMix64;

    #[test]
    fn inventory_property_never_duplicates_or_goes_negative() {
        let mut inv = Inventory::new(16, 100_000);
        let ids = ["stone", "iron_ore", "fibre", "wood", "water", "crystal"];
        let mut tracked: BTreeMap<&str, u64> = BTreeMap::new();
        let mut rng = SplitMix64::new(0x1234_5678_9ABC_DEF0);

        for _ in 0..2_000 {
            let item = ids[rng.next_range_u64(ids.len() as u64) as usize];
            let qty = (rng.next_range_u64(10) + 1) as u32;
            if rng.next_range_u64(2) == 0 {
                if inv.add(item, qty).is_ok() {
                    *tracked.entry(item).or_insert(0) += qty as u64;
                }
            } else {
                let before = inv.count_of(item);
                let res = inv.remove(item, qty);
                if before >= qty {
                    assert!(res.is_ok());
                    *tracked.entry(item).or_insert(0) -= qty as u64;
                } else {
                    assert_eq!(res, Err(ItemError::InsufficientItems));
                }
            }
            let expected_total: u64 = tracked.values().sum();
            assert_eq!(inv.total_items(), expected_total);
        }
    }

    #[test]
    fn craft_rolls_back_on_overweight_output() {
        let mut inv = Inventory::new(8, 250);
        inv.register_weight("iron_ore", 100);
        inv.register_weight("heavy_frame", 500);
        inv.add("iron_ore", 2).unwrap();
        assert_eq!(
            inv.craft(&[("iron_ore", 2)], "heavy_frame", 1),
            Err(ItemError::Overweight)
        );
        assert_eq!(inv.count_of("iron_ore"), 2);
        assert_eq!(inv.count_of("heavy_frame"), 0);
    }

    #[test]
    fn resource_node_respawns_after_timer() {
        let mut node = ResourceNode {
            remaining: 3,
            max_yield: 3,
            respawn_timer_s: 0.0,
            respawn_duration_s: 30.0,
        };
        assert_eq!(node.harvest(3), 3);
        assert_eq!(node.remaining, 0);
        node.tick(10.0);
        assert_eq!(node.remaining, 0);
        node.tick(25.0);
        assert_eq!(node.remaining, 3);
    }

    #[test]
    fn survival_vitals_handles_vacuum_and_recovery() {
        let mut v = SurvivalVitals::new();
        for _ in 0..10 {
            assert!(!v.tick(1.0, false, -25.0));
        }
        assert!(v.oxygen < 100.0 && v.oxygen > 0.0);
        // Drain oxygen to 0 (40 s total at 2.5/s), then confirm HP begins dropping.
        for _ in 0..35 {
            assert!(!v.tick(1.0, false, -25.0));
        }
        assert_eq!(v.oxygen, 0.0);
        assert!(v.health < 100.0 && v.health > 0.0);
        // Breathable air restores O2 before lethal HP loss.
        assert!(!v.tick(5.0, true, 20.0));
        assert!(v.oxygen > 0.0);
        // Prolonged vacuum eventually triggers checkpoint respawn.
        let mut dead = false;
        for _ in 0..60 {
            if v.tick(1.0, false, -25.0) {
                dead = true;
                break;
            }
        }
        assert!(dead);
    }

    #[test]
    fn build_grid_and_crop_growth_persist_across_reload() {
        let mut grid = BuildGrid::default();
        assert!(grid.place(0, 0, 0, BuildPieceKind::Floor));
        assert!(!grid.place(0, 0, 0, BuildPieceKind::Wall));
        assert_eq!(grid.remove(0, 0, 0), Some(BuildPieceKind::Floor));
        assert!(grid.is_empty());

        let mut crop = CropPlot::new(120.0);
        crop.tilled = true;
        crop.watered = true;
        crop.planted_epoch_s = 1000;
        crop.advance_from_reload(1060);
        assert!((crop.progress - 0.5).abs() < 1e-4);
        assert!(!crop.is_ready());
        crop.advance_from_reload(1150);
        assert!(crop.is_ready());
    }
}
