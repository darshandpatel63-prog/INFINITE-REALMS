using Godot;

namespace InfiniteRealms;

/// <summary>
/// Real playable Varuna-Minor 3D world scene controller for Gate G1.
/// Runs the scripted G1 walk/jump/camera/settings autotest when launched via Main.tscn -- --autotest=g1.
/// </summary>
public partial class VarunaWorld : Node3D
{
    private PlayerController? _player;
    private TouchHud? _hud;
    private SettingsPanel? _settings;
    private DebugOverlay? _debug;

    public override void _Ready()
    {
        GameSettings.ApplyToEngine(GetViewport());

        _player = GetNodeOrNull<PlayerController>("Player");
        _settings = GetNodeOrNull<SettingsPanel>("SettingsPanel");
        _hud = GetNodeOrNull<TouchHud>("TouchHud");
        _debug = GetNodeOrNull<DebugOverlay>("DebugOverlay");

        if (_hud is not null)
        {
            _hud.Player = _player;
            _hud.Settings = _settings;
        }
        if (_settings is not null)
        {
            _settings.Visible = false;
        }

        if (Boot.PendingG1Autotest)
        {
            var harness = new AutoTestHarness { Name = "AutoTestHarness" };
            AddChild(harness);
            harness.Configure("g1", Boot.PendingShotDir);
            _ = RunG1WorldTestAsync(harness);
        }
    }

    private async System.Threading.Tasks.Task RunG1WorldTestAsync(AutoTestHarness harness)
    {
        try
        {
            harness.AssertTrue(_player is not null, "PlayerController present in VarunaWorld");
            harness.AssertTrue(_hud is not null, "TouchHud present in VarunaWorld");
            harness.AssertTrue(_settings is not null, "SettingsPanel present in VarunaWorld");
            harness.AssertTrue(_debug is not null, "DebugOverlay present in VarunaWorld");

            // Let player settle onto terrain.
            await harness.WaitFramesAsync(25);
            Vector3 startPos = _player!.GlobalPosition;
            await harness.CaptureAsync("g1_world_3p.png");

            // 1. Walk forward using touch input driven into Rust MoveStep.
            _player.TouchMoveInput = new Vector2(0f, -1f);
            await harness.WaitFramesAsync(45);
            _player.TouchMoveInput = Vector2.Zero;
            Vector3 afterWalk = _player.GlobalPosition;
            float walked = new Vector2(afterWalk.X - startPos.X, afterWalk.Z - startPos.Z).Length();
            harness.AssertTrue(walked > 1.0f, $"Walk moved player {walked:0.00} m (> 1.0 m)");
            harness.AssertTrue(_player.ObservedWalkState, "Rust MoveState entered Walk");

            // 2. Sprint + Jump driven through Rust MoveStep.
            _player.TouchMoveInput = new Vector2(0f, -1f);
            _player.TouchSprintActive = true;
            _player.TouchJumpRequested = true;
            await harness.WaitFramesAsync(30);
            _player.TouchMoveInput = Vector2.Zero;
            _player.TouchSprintActive = false;
            harness.AssertTrue(_player.ObservedJumpState, "Rust MoveState entered Jump");
            harness.AssertTrue(_player.MaxYObserved > afterWalk.Y + 0.3f, $"Jump lifted player (maxY={_player.MaxYObserved:0.00}, base={afterWalk.Y:0.00})");

            // 3. Toggle to First-Person camera and capture screenshot.
            _player.TogglePerspective();
            harness.AssertTrue(_player.IsFirstPerson, "Camera toggled to first-person");
            harness.AssertTrue(_player.SpringLength == 0.0f, "First-person SpringArm length is 0");
            await harness.CaptureAsync("g1_world_1p.png");

            // 4. Open Settings, change & persist values, capture screenshot, reload & verify.
            _settings!.ShowPanel();
            _settings.ApplyValues(QualityProfile.Low, 0.005f, 0.6f);
            await harness.CaptureAsync("g1_settings.png");

            GameSettings.Current.Quality = QualityProfile.High;
            GameSettings.Current.LookSensitivity = 0.001f;
            GameSettings.Load();
            harness.AssertTrue(GameSettings.Current.Quality == QualityProfile.Low, "Settings Quality persisted as Low");
            harness.AssertTrue(Mathf.Abs(GameSettings.Current.LookSensitivity - 0.005f) < 0.0001f, "Settings LookSensitivity persisted as 0.005");

            harness.Pass($"G1 verified: walked={walked:0.00}m jumpMaxY={_player.MaxYObserved:0.00} 1P+Settings OK");
        }
        catch (System.Exception ex)
        {
            GD.PushError($"AUTOTEST_FAIL [g1-world]: {ex.Message}");
            GetTree().Quit(1);
        }
    }
}
