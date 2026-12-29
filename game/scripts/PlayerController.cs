using Godot;

namespace InfiniteRealms;

/// <summary>
/// Dual-perspective player controller backed directly by the authoritative Rust movement FSM
/// (<see cref="CoreInterop.MoveStep"/>). No movement speeds or stamina math are duplicated in C#.
/// </summary>
public partial class PlayerController : CharacterBody3D
{
    public bool IsFirstPerson { get; private set; }
    public Vector2 TouchMoveInput { get; set; }
    public bool TouchSprintActive { get; set; }
    public bool TouchCrouchActive { get; set; }
    public bool TouchJumpRequested { get; set; }

    public AnimMoveState CurrentMoveState { get; private set; } = AnimMoveState.Idle;
    public float Stamina { get; private set; } = 100.0f;
    public float SpringLength => _springArm?.SpringLength ?? 0.0f;
    public bool ObservedJumpState { get; private set; }
    public bool ObservedWalkState { get; private set; }
    public float MaxYObserved { get; private set; }

    private Node3D? _pivot;
    private SpringArm3D? _springArm;
    private Node3D? _visualRig;
    private PlayerAnimController? _anim;
    private float _pitch = -0.18f;
    private float _gravity = 9.4f; // Varuna-Minor gravity (Story Bible)

    public override void _Ready()
    {
        _pivot = GetNodeOrNull<Node3D>("CameraPivot");
        _springArm = GetNodeOrNull<SpringArm3D>("CameraPivot/SpringArm3D");
        _visualRig = GetNodeOrNull<Node3D>("VisualRig");
        _anim = GetNodeOrNull<PlayerAnimController>("VisualRig");
        MaxYObserved = GlobalPosition.Y;
        ApplyPerspective();
        if (_pivot is not null)
        {
            var r = _pivot.Rotation;
            r.X = _pitch;
            _pivot.Rotation = r;
        }
    }

    public void TogglePerspective()
    {
        IsFirstPerson = !IsFirstPerson;
        ApplyPerspective();
    }

    private void ApplyPerspective()
    {
        if (_springArm is not null)
        {
            _springArm.SpringLength = IsFirstPerson ? 0.0f : 5.5f;
        }
        if (_visualRig is not null)
        {
            _visualRig.Visible = !IsFirstPerson;
        }
    }

    public override void _UnhandledInput(InputEvent @event)
    {
        if (@event is InputEventMouseMotion mm && Input.MouseMode == Input.MouseModeEnum.Captured)
        {
            ApplyLookDelta(mm.Relative);
        }
        else if (@event is InputEventScreenDrag drag)
        {
            ApplyLookDelta(drag.Relative);
        }
        else if (@event is InputEventKey key && key.Pressed && !key.Echo && key.Keycode == Key.V)
        {
            TogglePerspective();
        }
    }

    public void ApplyLookDelta(Vector2 relative)
    {
        float sens = GameSettings.Current.LookSensitivity;
        RotateY(-relative.X * sens);
        _pitch = Mathf.Clamp(_pitch - relative.Y * sens, -1.25f, 1.0f);
        if (_pivot is not null)
        {
            var rot = _pivot.Rotation;
            rot.X = _pitch;
            _pivot.Rotation = rot;
        }
    }

    public override void _PhysicsProcess(double delta)
    {
        float dt = (float)delta;
        Vector2 move = TouchMoveInput;
        if (Input.IsKeyPressed(Key.W)) move.Y -= 1f;
        if (Input.IsKeyPressed(Key.S)) move.Y += 1f;
        if (Input.IsKeyPressed(Key.A)) move.X -= 1f;
        if (Input.IsKeyPressed(Key.D)) move.X += 1f;
        if (move.LengthSquared() > 1f) move = move.Normalized();

        bool sprint = Input.IsKeyPressed(Key.Shift) || TouchSprintActive;
        bool crouch = Input.IsKeyPressed(Key.C) || TouchCrouchActive;
        bool jump = Input.IsKeyPressed(Key.Space) || TouchJumpRequested;
        TouchJumpRequested = false;

        var vel = Velocity;
        bool inWater = GlobalPosition.Y < -1.1f;

        // Authoritative movement decision comes solely from Rust core (core/src/movement.rs).
        var rustInput = new CoreInterop.MoveInput
        {
            MoveMagnitude = move.Length(),
            Sprint = (byte)(sprint ? 1 : 0),
            Crouch = (byte)(crouch ? 1 : 0),
            Jump = (byte)(jump ? 1 : 0),
            Grounded = (byte)(IsOnFloor() ? 1 : 0),
            InWater = (byte)(inWater ? 1 : 0),
            OnLadder = 0,
            VerticalVel = vel.Y,
            Dt = dt,
        };
        var outState = CoreInterop.MoveStep((uint)CurrentMoveState, Stamina, rustInput);
        CurrentMoveState = (AnimMoveState)outState.State;
        Stamina = outState.Stamina;

        if (CurrentMoveState == AnimMoveState.Walk) ObservedWalkState = true;
        if (CurrentMoveState == AnimMoveState.Jump) ObservedJumpState = true;

        if (outState.JumpImpulse > 0f)
        {
            vel.Y = outState.JumpImpulse;
        }
        else if (!IsOnFloor() && !inWater)
        {
            vel.Y -= _gravity * dt;
        }
        else if (inWater && vel.Y < 0f)
        {
            vel.Y = Mathf.Lerp(vel.Y, 0.2f, dt * 4f);
        }

        Vector3 dir = Transform.Basis * new Vector3(move.X, 0f, move.Y);
        if (dir.LengthSquared() > 0.0001f)
        {
            dir = dir.Normalized();
            vel.X = dir.X * outState.SpeedMs;
            vel.Z = dir.Z * outState.SpeedMs;
        }
        else
        {
            vel.X = 0f;
            vel.Z = 0f;
        }

        Velocity = vel;
        MoveAndSlide();
        if (GlobalPosition.Y > MaxYObserved) MaxYObserved = GlobalPosition.Y;

        _anim?.ApplyState(CurrentMoveState, dt);
    }
}
