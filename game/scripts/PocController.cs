using Godot;

namespace InfiniteRealms;

/// <summary>
/// Dual-perspective (third-person default, first-person toggle) camera & input controller.
/// Supports both keyboard/mouse and touch virtual stick + drag-look from day one.
/// </summary>
public partial class PocController : CharacterBody3D
{
    [Export] public float WalkSpeed { get; set; } = 6.0f;
    [Export] public float SprintSpeed { get; set; } = 10.5f;
    [Export] public float JumpVelocity { get; set; } = 6.2f;
    [Export] public float LookSensitivity { get; set; } = 0.003f;

    public bool IsFirstPerson { get; private set; }
    public Vector2 TouchMoveInput { get; set; }
    public bool TouchJumpRequested { get; set; }

    private Node3D? _pivot;
    private SpringArm3D? _springArm;
    private Camera3D? _camera;
    private float _pitch;
    private float _gravity = 9.8f;

    public override void _Ready()
    {
        _gravity = (float)ProjectSettings.GetSetting("physics/3d/default_gravity", 9.8f);
        _pivot = GetNodeOrNull<Node3D>("CameraPivot");
        _springArm = GetNodeOrNull<SpringArm3D>("CameraPivot/SpringArm3D");
        _camera = GetNodeOrNull<Camera3D>("CameraPivot/SpringArm3D/Camera3D");
        ApplyPerspective();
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
        RotateY(-relative.X * LookSensitivity);
        _pitch = Mathf.Clamp(_pitch - relative.Y * LookSensitivity, -1.25f, 1.1f);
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
        var vel = Velocity;
        if (!IsOnFloor())
        {
            vel.Y -= _gravity * dt;
        }

        bool jump = Input.IsKeyPressed(Key.Space) || TouchJumpRequested;
        TouchJumpRequested = false;
        if (jump && IsOnFloor())
        {
            vel.Y = JumpVelocity;
        }

        Vector2 move = TouchMoveInput;
        if (Input.IsKeyPressed(Key.W)) move.Y -= 1f;
        if (Input.IsKeyPressed(Key.S)) move.Y += 1f;
        if (Input.IsKeyPressed(Key.A)) move.X -= 1f;
        if (Input.IsKeyPressed(Key.D)) move.X += 1f;
        if (move.LengthSquared() > 1f) move = move.Normalized();

        bool sprint = Input.IsKeyPressed(Key.Shift);
        float speed = sprint ? SprintSpeed : WalkSpeed;
        Vector3 dir = (Transform.Basis * new Vector3(move.X, 0f, move.Y));
        vel.X = dir.X * speed;
        vel.Z = dir.Z * speed;
        Velocity = vel;
        MoveAndSlide();
    }
}
