//! Authoritative player movement finite-state machine (Phase 1 Task 1.1).
//!
//! States: Idle, Walk, Sprint, Jump, Crouch, Climb, Swim, Fall.
//! Enforces legal transitions and stamina rules in one place (no duplication in C#).

#[repr(u32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MoveState {
    Idle = 0,
    Walk = 1,
    Sprint = 2,
    Jump = 3,
    Crouch = 4,
    Climb = 5,
    Swim = 6,
    Fall = 7,
}

#[repr(C)]
#[derive(Debug, Clone, Copy)]
pub struct MoveInput {
    pub move_magnitude: f32,
    pub sprint: u8,
    pub crouch: u8,
    pub jump: u8,
    pub grounded: u8,
    pub in_water: u8,
    pub on_ladder: u8,
    pub vertical_vel: f32,
    pub dt: f32,
}

#[repr(C)]
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct MoveOutput {
    pub state: u32,
    pub speed_m_s: f32,
    pub stamina: f32,
    pub jump_impulse: f32,
}

pub const WALK_SPEED: f32 = 5.5;
pub const SPRINT_SPEED: f32 = 9.5;
pub const CROUCH_SPEED: f32 = 2.8;
pub const SWIM_SPEED: f32 = 4.2;
pub const CLIMB_SPEED: f32 = 3.2;
pub const JUMP_IMPULSE: f32 = 6.2;

pub fn step_movement(current: MoveState, stamina: f32, input: MoveInput) -> MoveOutput {
    let dt = input.dt.clamp(0.0, 0.25);
    let moving = input.move_magnitude.clamp(0.0, 1.0) > 0.05;
    let grounded = input.grounded != 0;
    let in_water = input.in_water != 0;
    let on_ladder = input.on_ladder != 0;
    let want_sprint = input.sprint != 0;
    let want_crouch = input.crouch != 0;
    let want_jump = input.jump != 0;

    let mut next_stamina = stamina.clamp(0.0, 100.0);
    let mut jump_impulse = 0.0;

    let next_state = if in_water {
        MoveState::Swim
    } else if on_ladder {
        if want_jump {
            jump_impulse = JUMP_IMPULSE * 0.8;
            MoveState::Jump
        } else {
            MoveState::Climb
        }
    } else if !grounded {
        if current == MoveState::Jump && input.vertical_vel > 0.2 {
            MoveState::Jump
        } else {
            MoveState::Fall
        }
    } else if want_jump && !want_crouch {
        jump_impulse = JUMP_IMPULSE;
        next_stamina = (next_stamina - 6.0).max(0.0);
        MoveState::Jump
    } else if want_crouch {
        MoveState::Crouch
    } else if moving && want_sprint && next_stamina > 1.0 {
        next_stamina = (next_stamina - 14.0 * dt).max(0.0);
        MoveState::Sprint
    } else if moving {
        MoveState::Walk
    } else {
        MoveState::Idle
    };

    if next_state != MoveState::Sprint && next_state != MoveState::Jump {
        let regen = match next_state {
            MoveState::Idle | MoveState::Crouch => 18.0,
            MoveState::Walk | MoveState::Swim => 9.0,
            MoveState::Climb => 4.0,
            MoveState::Fall | MoveState::Sprint | MoveState::Jump => 0.0,
        };
        next_stamina = (next_stamina + regen * dt).min(100.0);
    }

    let speed_m_s = match next_state {
        MoveState::Idle => 0.0,
        MoveState::Walk => WALK_SPEED * input.move_magnitude.clamp(0.0, 1.0),
        MoveState::Sprint => SPRINT_SPEED * input.move_magnitude.clamp(0.0, 1.0),
        MoveState::Crouch => CROUCH_SPEED * input.move_magnitude.clamp(0.0, 1.0),
        MoveState::Swim => SWIM_SPEED * input.move_magnitude.clamp(0.0, 1.0),
        MoveState::Climb => CLIMB_SPEED * input.move_magnitude.clamp(0.0, 1.0),
        MoveState::Jump | MoveState::Fall => {
            WALK_SPEED * 0.85 * input.move_magnitude.clamp(0.0, 1.0)
        }
    };

    MoveOutput {
        state: next_state as u32,
        speed_m_s,
        stamina: next_stamina,
        jump_impulse,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn base_input() -> MoveInput {
        MoveInput {
            move_magnitude: 0.0,
            sprint: 0,
            crouch: 0,
            jump: 0,
            grounded: 1,
            in_water: 0,
            on_ladder: 0,
            vertical_vel: 0.0,
            dt: 0.1,
        }
    }

    #[test]
    fn covers_all_eight_states_and_recovers_stamina() {
        let o_idle = step_movement(MoveState::Idle, 50.0, base_input());
        assert_eq!(o_idle.state, MoveState::Idle as u32);
        assert!(o_idle.stamina > 50.0);

        let mut i = base_input();
        i.move_magnitude = 1.0;
        let o_walk = step_movement(MoveState::Idle, 100.0, i);
        assert_eq!(o_walk.state, MoveState::Walk as u32);
        assert!((o_walk.speed_m_s - WALK_SPEED).abs() < 1e-4);

        i.sprint = 1;
        let o_sprint = step_movement(MoveState::Walk, 100.0, i);
        assert_eq!(o_sprint.state, MoveState::Sprint as u32);
        assert!(o_sprint.stamina < 100.0);

        // Exhausted stamina drops back to Walk (never stuck in Sprint).
        let o_exhaust = step_movement(MoveState::Sprint, 0.5, i);
        assert_eq!(o_exhaust.state, MoveState::Walk as u32);

        i.crouch = 1;
        assert_eq!(
            step_movement(MoveState::Walk, 50.0, i).state,
            MoveState::Crouch as u32
        );

        i.crouch = 0;
        i.jump = 1;
        let o_jump = step_movement(MoveState::Walk, 50.0, i);
        assert_eq!(o_jump.state, MoveState::Jump as u32);
        assert!(o_jump.jump_impulse > 0.0);

        i.jump = 0;
        i.grounded = 0;
        i.vertical_vel = -2.0;
        assert_eq!(
            step_movement(MoveState::Jump, 50.0, i).state,
            MoveState::Fall as u32
        );

        i.on_ladder = 1;
        assert_eq!(
            step_movement(MoveState::Fall, 50.0, i).state,
            MoveState::Climb as u32
        );

        i.in_water = 1;
        assert_eq!(
            step_movement(MoveState::Climb, 50.0, i).state,
            MoveState::Swim as u32
        );

        // Exiting water onto ground never stays stuck in Swim.
        let o_exit = step_movement(MoveState::Swim, 50.0, base_input());
        assert_eq!(o_exit.state, MoveState::Idle as u32);
    }
}
