using Godot;

namespace InfiniteRealms;

public enum AnimMoveState
{
    Idle = 0,
    Walk = 1,
    Sprint = 2,
    Jump = 3,
    Crouch = 4,
    Climb = 5,
    Swim = 6,
    Fall = 7,
}

/// <summary>
/// Maps every authoritative Rust MoveState to a procedural rig animation state (Task 1.3).
/// </summary>
public partial class PlayerAnimController : Node3D
{
    public AnimMoveState CurrentState { get; private set; } = AnimMoveState.Idle;
    private float _phase;

    public void ApplyState(AnimMoveState state, float dt)
    {
        CurrentState = state;
        _phase += dt * state switch
        {
            AnimMoveState.Sprint => 12f,
            AnimMoveState.Walk => 7.5f,
            AnimMoveState.Climb => 6f,
            AnimMoveState.Swim => 5f,
            _ => 2f,
        };

        float targetScaleY = state == AnimMoveState.Crouch ? 0.65f : 1.0f;
        float bob = (state is AnimMoveState.Walk or AnimMoveState.Sprint or AnimMoveState.Swim)
            ? Mathf.Sin(_phase) * (state == AnimMoveState.Sprint ? 0.08f : 0.04f)
            : 0f;
        Scale = Scale.Lerp(new Vector3(1f, targetScaleY, 1f), Mathf.Clamp(dt * 12f, 0f, 1f));
        Position = new Vector3(0f, bob, 0f);
    }
}
