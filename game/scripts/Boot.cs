using Godot;

namespace InfiniteRealms;

/// <summary>
/// Bootstrap entrypoint for Main.tscn. Verifies Rust core and platform adapter,
/// displays a visible status screen (expanded into the full Start Screen in G1),
/// and runs AutoTestHarness when launched with -- --autotest=f0.
/// </summary>
public partial class Boot : Control
{
    public const string BuildLabel = "INFINITE REALMS — Phase 0 / Gate F0";
    private Label? _statusLabel;

    public override void _Ready()
    {
        _statusLabel = GetNodeOrNull<Label>("Center/VBox/StatusLabel");

        GD.Print("INFINITE REALMS — Phase 0 Task 0.2 Boot");
        string coreLine;
        try
        {
            var (ok, summary) = CoreInterop.RunSelfCheck();
            coreLine = summary;
            if (ok) GD.Print(summary);
            else GD.PushError(summary);
        }
        catch (System.Exception ex)
        {
            coreLine = $"CORE_LOAD_ERROR: {ex.GetType().Name}: {ex.Message}";
            GD.PushError(coreLine);
        }

        IPlatformBridge bridge = new PlatformBridge();
        string bridgeLine = $"BRIDGE_OK adapter={bridge.AdapterName} ping={bridge.Ping()}";
        GD.Print(bridgeLine);

        if (_statusLabel is not null)
        {
            _statusLabel.Text = $"{BuildLabel}\n{coreLine}\n{bridgeLine}";
        }

        var (autoEnabled, mode, shotDir) = AutoTestHarness.ParseArgs();
        if (autoEnabled && mode == "f0")
        {
            var harness = new AutoTestHarness { Name = "AutoTestHarness" };
            AddChild(harness);
            harness.Configure(mode, shotDir);
            _ = RunF0TestAsync(harness, coreLine);
        }
    }

    private async System.Threading.Tasks.Task RunF0TestAsync(AutoTestHarness harness, string coreLine)
    {
        try
        {
            harness.AssertTrue(coreLine.StartsWith("CORE_OK"), $"Rust core check passed ({coreLine})");
            harness.AssertTrue(_statusLabel is not null && !string.IsNullOrEmpty(_statusLabel.Text), "Status label visible");
            await harness.CaptureAsync("f0_boot.png");
            harness.Pass("F0 screenshot harness verified on Main.tscn");
        }
        catch (System.Exception ex)
        {
            GD.PushError($"AUTOTEST_FAIL [f0]: {ex.Message}");
            GetTree().Quit(1);
        }
    }
}
