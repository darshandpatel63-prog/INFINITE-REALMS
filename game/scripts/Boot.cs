using Godot;

namespace InfiniteRealms;

/// <summary>
/// Start screen controller for Main.tscn with "Play (guest)" button, Settings panel,
/// Rust core verification, and G1 scripted autotest trigger.
/// </summary>
public partial class Boot : Control
{
    public const string WorldScenePath = "res://scenes/VarunaWorld.tscn";
    public static bool PendingG1Autotest { get; set; }
    public static string PendingShotDir { get; set; } = "";
    public static string LastCoreLine { get; private set; } = "";
    public static string LastBridgeLine { get; private set; } = "";

    private Label? _statusLabel;
    private Button? _playButton;
    private Button? _settingsButton;
    private SettingsPanel? _settingsPanel;

    public override void _Ready()
    {
        GameSettings.Load();
        GameSettings.ApplyToEngine(GetViewport());

        _statusLabel = GetNodeOrNull<Label>("Center/VBox/StatusLabel");
        _playButton = GetNodeOrNull<Button>("Center/VBox/Buttons/PlayButton");
        _settingsButton = GetNodeOrNull<Button>("Center/VBox/Buttons/SettingsButton");

        var title = GetNodeOrNull<Label>("Center/VBox/TitleLabel");
        if (title is not null) title.Text = Localization.Get("ui.title", "INFINITE REALMS");
        if (_playButton is not null)
        {
            _playButton.Text = Localization.Get("ui.play_guest", "Play (guest)");
            _playButton.Pressed += OnPlayPressed;
        }
        if (_settingsButton is not null)
        {
            _settingsButton.Text = Localization.Get("ui.settings", "Settings");
            _settingsButton.Pressed += OnSettingsPressed;
        }

        _settingsPanel = new SettingsPanel { Name = "SettingsPanel", Visible = false };
        AddChild(_settingsPanel);

        GD.Print("INFINITE REALMS — Phase 0 Task 0.2 Boot");
        try
        {
            var (ok, summary) = CoreInterop.RunSelfCheck();
            LastCoreLine = summary;
            if (ok) GD.Print(summary);
            else GD.PushError(summary);
        }
        catch (System.Exception ex)
        {
            LastCoreLine = $"CORE_LOAD_ERROR: {ex.GetType().Name}: {ex.Message}";
            GD.PushError(LastCoreLine);
        }

        IPlatformBridge bridge = new PlatformBridge();
        LastBridgeLine = $"BRIDGE_OK adapter={bridge.AdapterName} ping={bridge.Ping()}";
        GD.Print(LastBridgeLine);

        if (_statusLabel is not null)
        {
            _statusLabel.Text = $"Aster System — Varuna-Minor\n{LastCoreLine}\n{LastBridgeLine}";
        }

        var (autoEnabled, mode, shotDir) = AutoTestHarness.ParseArgs();
        if (autoEnabled && mode == "f0")
        {
            var harness = new AutoTestHarness { Name = "AutoTestHarness" };
            AddChild(harness);
            harness.Configure(mode, shotDir);
            _ = RunF0TestAsync(harness);
        }
        else if (autoEnabled && mode == "g1")
        {
            PendingG1Autotest = true;
            PendingShotDir = shotDir;
            var harness = new AutoTestHarness { Name = "AutoTestHarness" };
            AddChild(harness);
            harness.Configure(mode, shotDir);
            _ = RunG1StartScreenAsync(harness);
        }
    }

    public override void _ExitTree()
    {
        if (_playButton is not null) _playButton.Pressed -= OnPlayPressed;
        if (_settingsButton is not null) _settingsButton.Pressed -= OnSettingsPressed;
    }

    private void OnPlayPressed()
    {
        Error err = GetTree().ChangeSceneToFile(WorldScenePath);
        if (err != Error.Ok)
        {
            GD.PushError($"Failed to load {WorldScenePath}: {err}");
        }
    }

    private void OnSettingsPressed()
    {
        _settingsPanel?.ShowPanel();
    }

    private async System.Threading.Tasks.Task RunF0TestAsync(AutoTestHarness harness)
    {
        try
        {
            harness.AssertTrue(LastCoreLine.StartsWith("CORE_OK"), $"Rust core check passed ({LastCoreLine})");
            await harness.CaptureAsync("f0_boot.png");
            harness.Pass("F0 screenshot harness verified on Main.tscn");
        }
        catch (System.Exception ex)
        {
            GD.PushError($"AUTOTEST_FAIL [f0]: {ex.Message}");
            GetTree().Quit(1);
        }
    }

    private async System.Threading.Tasks.Task RunG1StartScreenAsync(AutoTestHarness harness)
    {
        try
        {
            harness.AssertTrue(LastCoreLine.StartsWith("CORE_OK"), $"Rust core check passed ({LastCoreLine})");
            harness.AssertTrue(_playButton is not null && _playButton.Visible, "Play (guest) button visible");
            harness.AssertTrue(_playButton!.Text == "Play (guest)", $"Start button text is '{_playButton.Text}'");
            await harness.CaptureAsync("g1_start_screen.png");
            // Drive the real UI button signal to enter the 3D world.
            _playButton.EmitSignal(BaseButton.SignalName.Pressed);
        }
        catch (System.Exception ex)
        {
            GD.PushError($"AUTOTEST_FAIL [g1-start]: {ex.Message}");
            GetTree().Quit(1);
        }
    }
}
