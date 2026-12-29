using Godot;

namespace InfiniteRealms;

/// <summary>
/// On-screen touch controls + stamina/state HUD for G1 playable vertical slice.
/// </summary>
public partial class TouchHud : CanvasLayer
{
    public PlayerController? Player { get; set; }
    public SettingsPanel? Settings { get; set; }

    private ProgressBar? _staminaBar;
    private Label? _stateLabel;
    private Button? _camBtn;
    private Button? _settingsBtn;
    private Button? _menuBtn;
    private Button? _sprintBtn;
    private Button? _crouchBtn;
    private Button? _jumpBtn;

    private bool _upHeld;
    private bool _downHeld;
    private bool _leftHeld;
    private bool _rightHeld;

    public override void _Ready()
    {
        Layer = 10;
        BuildHud();
    }

    private void BuildHud()
    {
        // Top-right utility bar: Camera, Settings, Menu
        var topRight = new HBoxContainer();
        topRight.SetAnchorsPreset(Control.LayoutPreset.TopRight);
        topRight.GrowHorizontal = Control.GrowDirection.Begin;
        topRight.OffsetLeft = -330;
        topRight.OffsetTop = 14;
        topRight.OffsetRight = -14;
        topRight.OffsetBottom = 56;
        topRight.AddThemeConstantOverride("separation", 8);
        AddChild(topRight);

        _camBtn = MakeButton(Localization.Get("ui.camera.toggle", "Camera"), 96, 40);
        _camBtn.Pressed += () => Player?.TogglePerspective();
        topRight.AddChild(_camBtn);

        _settingsBtn = MakeButton(Localization.Get("ui.settings", "Settings"), 96, 40);
        _settingsBtn.Pressed += () => Settings?.ShowPanel();
        topRight.AddChild(_settingsBtn);

        _menuBtn = MakeButton("Menu", 84, 40);
        _menuBtn.Pressed += () => GetTree().ChangeSceneToFile("res://scenes/Main.tscn");
        topRight.AddChild(_menuBtn);

        // Top-center compact stamina + state pill
        var statusBox = new VBoxContainer();
        statusBox.SetAnchorsPreset(Control.LayoutPreset.TopWide);
        statusBox.OffsetLeft = 490;
        statusBox.OffsetRight = -490;
        statusBox.OffsetTop = 14;
        statusBox.AddThemeConstantOverride("separation", 4);
        AddChild(statusBox);

        _stateLabel = new Label
        {
            Text = "Varuna-Minor | Idle",
            HorizontalAlignment = HorizontalAlignment.Center,
        };
        statusBox.AddChild(_stateLabel);

        _staminaBar = new ProgressBar
        {
            MinValue = 0,
            MaxValue = 100,
            Value = 100,
            ShowPercentage = false,
            CustomMinimumSize = new Vector2(220, 12),
        };
        statusBox.AddChild(_staminaBar);

        // Bottom-left touch move pad
        var pad = new GridContainer { Columns = 3 };
        pad.SetAnchorsPreset(Control.LayoutPreset.BottomLeft);
        pad.OffsetLeft = 24;
        pad.OffsetBottom = -24;
        pad.OffsetTop = -196;
        pad.OffsetRight = 196;
        pad.AddThemeConstantOverride("h_separation", 6);
        pad.AddThemeConstantOverride("v_separation", 6);
        AddChild(pad);

        pad.AddChild(new Control());
        pad.AddChild(MakeHoldButton("▲", v => _upHeld = v));
        pad.AddChild(new Control());
        pad.AddChild(MakeHoldButton("◀", v => _leftHeld = v));
        pad.AddChild(new Control());
        pad.AddChild(MakeHoldButton("▶", v => _rightHeld = v));
        pad.AddChild(new Control());
        pad.AddChild(MakeHoldButton("▼", v => _downHeld = v));
        pad.AddChild(new Control());

        // Bottom-right touch action buttons
        var actions = new HBoxContainer();
        actions.SetAnchorsPreset(Control.LayoutPreset.BottomRight);
        actions.GrowHorizontal = Control.GrowDirection.Begin;
        actions.OffsetLeft = -320;
        actions.OffsetTop = -92;
        actions.OffsetRight = -24;
        actions.OffsetBottom = -24;
        actions.AddThemeConstantOverride("separation", 10);
        AddChild(actions);

        _crouchBtn = MakeButton("Crouch", 86, 56);
        _crouchBtn.ToggleMode = true;
        _crouchBtn.Toggled += on => { if (Player is not null) Player.TouchCrouchActive = on; };
        actions.AddChild(_crouchBtn);

        _sprintBtn = MakeButton("Sprint", 86, 56);
        _sprintBtn.ToggleMode = true;
        _sprintBtn.Toggled += on => { if (Player is not null) Player.TouchSprintActive = on; };
        actions.AddChild(_sprintBtn);

        _jumpBtn = MakeButton("Jump", 96, 62);
        _jumpBtn.Pressed += () => { if (Player is not null) Player.TouchJumpRequested = true; };
        actions.AddChild(_jumpBtn);
    }

    private Button MakeButton(string text, int w, int h)
    {
        return new Button
        {
            Text = text,
            CustomMinimumSize = new Vector2(w, h),
            FocusMode = Control.FocusModeEnum.None,
        };
    }

    private Button MakeHoldButton(string text, System.Action<bool> setter)
    {
        var btn = MakeButton(text, 52, 52);
        btn.ButtonDown += () => setter(true);
        btn.ButtonUp += () => setter(false);
        return btn;
    }

    public override void _Process(double delta)
    {
        if (Player is null) return;
        float x = (_rightHeld ? 1f : 0f) - (_leftHeld ? 1f : 0f);
        float y = (_downHeld ? 1f : 0f) - (_upHeld ? 1f : 0f);
        var move = new Vector2(x, y);
        if (move.LengthSquared() > 1f) move = move.Normalized();

        if (!Boot.PendingG1Autotest)
        {
            Player.TouchMoveInput = move;
        }
        if (_staminaBar is not null) _staminaBar.Value = Player.Stamina;
        if (_stateLabel is not null)
        {
            string cam = Player.IsFirstPerson ? "1P" : "3P";
            _stateLabel.Text = $"Varuna-Minor | {Player.CurrentMoveState} | {cam}";
        }
    }
}
