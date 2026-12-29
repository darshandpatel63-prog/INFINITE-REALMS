//! Authoritative non-graphic energy combat & game-mode rules (Phase 4 Tasks 4.1–4.7).
//!
//! Design constraints (work order Section 4 & Section 9):
//! - Age 13+, non-graphic energy tools, no gore, no loot boxes.
//! - Bots receive ONLY `BotPerception` (line-of-sight gated) — never hidden player state.
//! - Mode loadouts live inside `ModeSession`, structurally isolated from campaign `Inventory`.

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EnergyTool {
    PulsePistol,
    ArcRifle,
    ScatterEmitter,
}

#[derive(Debug, Clone, Copy)]
pub struct ToolSpec {
    pub base_damage: f32,
    pub max_range_m: f32,
    pub mag_size: u32,
    pub reload_s: f32,
}

impl EnergyTool {
    pub const fn spec(self) -> ToolSpec {
        match self {
            EnergyTool::PulsePistol => ToolSpec {
                base_damage: 18.0,
                max_range_m: 38.0,
                mag_size: 12,
                reload_s: 1.2,
            },
            EnergyTool::ArcRifle => ToolSpec {
                base_damage: 32.0,
                max_range_m: 85.0,
                mag_size: 8,
                reload_s: 1.8,
            },
            EnergyTool::ScatterEmitter => ToolSpec {
                base_damage: 44.0,
                max_range_m: 16.0,
                mag_size: 5,
                reload_s: 2.0,
            },
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Combatant {
    pub id: u32,
    pub team: u8,
    pub hp: f32,
    pub shield: f32,
    pub alive: bool,
}

/// Applies non-graphic energy damage with range falloff, cover mitigation, and friendly-fire guard.
pub fn apply_hit(
    attacker_team: u8,
    target: &mut Combatant,
    tool: EnergyTool,
    distance_m: f32,
    in_cover: bool,
) -> f32 {
    if !target.alive || target.team == attacker_team {
        return 0.0;
    }
    let spec = tool.spec();
    if distance_m > spec.max_range_m {
        return 0.0;
    }
    let falloff = (1.0 - (distance_m / spec.max_range_m) * 0.5).clamp(0.4, 1.0);
    let cover_mult = if in_cover { 0.55 } else { 1.0 };
    let dmg = (spec.base_damage * falloff * cover_mult).max(0.0);

    let shield_absorbed = target.shield.min(dmg);
    target.shield -= shield_absorbed;
    let remaining = dmg - shield_absorbed;
    target.hp = (target.hp - remaining).max(0.0);
    if target.hp <= 0.0 {
        target.alive = false;
    }
    dmg
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum BotDifficulty {
    Easy,
    Normal,
    Hard,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum BotState {
    Patrol,
    Detect,
    TakeCover,
    Attack,
    Retreat,
}

/// Strictly bounded sensory input — bots never see unspotted/hidden players.
#[derive(Debug, Clone, Copy)]
pub struct BotPerception {
    pub has_line_of_sight: bool,
    pub spotted_distance_m: f32,
    pub self_hp_ratio: f32,
    pub cover_nearby: bool,
}

pub fn step_bot(current: BotState, diff: BotDifficulty, p: BotPerception) -> BotState {
    let retreat_hp = match diff {
        BotDifficulty::Easy => 0.45,
        BotDifficulty::Normal => 0.30,
        BotDifficulty::Hard => 0.20,
    };
    if p.self_hp_ratio < retreat_hp {
        return if p.cover_nearby {
            BotState::TakeCover
        } else {
            BotState::Retreat
        };
    }
    if !p.has_line_of_sight {
        return BotState::Patrol;
    }
    match current {
        BotState::Patrol => BotState::Detect,
        BotState::Detect => {
            if p.spotted_distance_m < 45.0 {
                BotState::Attack
            } else if p.cover_nearby {
                BotState::TakeCover
            } else {
                BotState::Detect
            }
        }
        BotState::TakeCover => {
            if p.self_hp_ratio > retreat_hp + 0.2 {
                BotState::Attack
            } else {
                BotState::TakeCover
            }
        }
        BotState::Attack => BotState::Attack,
        BotState::Retreat => BotState::Patrol,
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ModeKind {
    Tdm4v4,
    CompactArena,
    DropInSurvival,
}

#[derive(Debug, Clone)]
pub struct ModeSession {
    pub mode: ModeKind,
    pub loadout: Vec<EnergyTool>,
    pub score_team_a: u32,
    pub score_team_b: u32,
    pub score_limit: u32,
    pub storm_radius_m: f32,
    pub alive_count: u32,
    pub winner_team: Option<u8>,
}

impl ModeSession {
    pub fn start(mode: ModeKind) -> Self {
        let (limit, alive, storm) = match mode {
            ModeKind::Tdm4v4 => (25, 8, 0.0),
            ModeKind::CompactArena => (15, 6, 0.0),
            ModeKind::DropInSurvival => (1, 16, 400.0),
        };
        Self {
            mode,
            loadout: vec![EnergyTool::PulsePistol, EnergyTool::ArcRifle],
            score_team_a: 0,
            score_team_b: 0,
            score_limit: limit,
            storm_radius_m: storm,
            alive_count: alive,
            winner_team: None,
        }
    }

    pub fn record_ko(&mut self, scoring_team: u8) {
        if self.winner_team.is_some() {
            return;
        }
        match self.mode {
            ModeKind::Tdm4v4 | ModeKind::CompactArena => {
                if scoring_team == 0 {
                    self.score_team_a += 1;
                    if self.score_team_a >= self.score_limit {
                        self.winner_team = Some(0);
                    }
                } else {
                    self.score_team_b += 1;
                    if self.score_team_b >= self.score_limit {
                        self.winner_team = Some(1);
                    }
                }
            }
            ModeKind::DropInSurvival => {
                self.alive_count = self.alive_count.saturating_sub(1);
                if self.alive_count <= 1 {
                    self.winner_team = Some(scoring_team);
                }
            }
        }
    }

    pub fn shrink_storm(&mut self, dt_s: f32) {
        if self.mode == ModeKind::DropInSurvival {
            self.storm_radius_m = (self.storm_radius_m - dt_s.max(0.0) * 5.0).max(12.0);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn energy_damage_respects_team_range_cover_and_shields() {
        let mut ally = Combatant {
            id: 1,
            team: 0,
            hp: 100.0,
            shield: 50.0,
            alive: true,
        };
        assert_eq!(
            apply_hit(0, &mut ally, EnergyTool::ArcRifle, 10.0, false),
            0.0
        );

        let mut foe = Combatant {
            id: 2,
            team: 1,
            hp: 100.0,
            shield: 20.0,
            alive: true,
        };
        assert_eq!(
            apply_hit(0, &mut foe, EnergyTool::ScatterEmitter, 40.0, false),
            0.0
        );
        let d_open = apply_hit(0, &mut foe, EnergyTool::ArcRifle, 10.0, false);
        assert!(d_open > 25.0);
        assert!(foe.shield == 0.0 && foe.hp < 100.0);

        let mut foe_cover = Combatant {
            id: 3,
            team: 1,
            hp: 100.0,
            shield: 0.0,
            alive: true,
        };
        let d_cover = apply_hit(0, &mut foe_cover, EnergyTool::ArcRifle, 10.0, true);
        assert!(d_cover < d_open);
    }

    #[test]
    fn bot_never_tracks_hidden_players() {
        let hidden = BotPerception {
            has_line_of_sight: false,
            spotted_distance_m: 1.0,
            self_hp_ratio: 1.0,
            cover_nearby: false,
        };
        assert_eq!(
            step_bot(BotState::Attack, BotDifficulty::Hard, hidden),
            BotState::Patrol
        );

        let low_hp = BotPerception {
            has_line_of_sight: true,
            spotted_distance_m: 12.0,
            self_hp_ratio: 0.15,
            cover_nearby: true,
        };
        assert_eq!(
            step_bot(BotState::Attack, BotDifficulty::Normal, low_hp),
            BotState::TakeCover
        );
    }

    #[test]
    fn all_three_modes_finish_cleanly() {
        let mut tdm = ModeSession::start(ModeKind::Tdm4v4);
        for _ in 0..25 {
            tdm.record_ko(0);
        }
        assert_eq!(tdm.winner_team, Some(0));

        let mut arena = ModeSession::start(ModeKind::CompactArena);
        for _ in 0..15 {
            arena.record_ko(1);
        }
        assert_eq!(arena.winner_team, Some(1));

        let mut br = ModeSession::start(ModeKind::DropInSurvival);
        br.shrink_storm(50.0);
        assert!(br.storm_radius_m < 400.0 && br.storm_radius_m >= 12.0);
        for _ in 0..15 {
            br.record_ko(0);
        }
        assert_eq!(br.winner_team, Some(0));
    }
}
