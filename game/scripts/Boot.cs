using Godot;

namespace InfiniteRealms;

/// <summary>
/// Bootstrap node verifying Godot 4.8 .NET and the Rust core C ABI boundary.
/// </summary>
public partial class Boot : Node
{
    public const string BuildLabel = "INFINITE REALMS — Phase 0 Task 0.2 Boot";

    public override void _Ready()
    {
        GD.Print(BuildLabel);
        try
        {
            var (ok, summary) = CoreInterop.RunSelfCheck();
            if (ok)
            {
                GD.Print(summary);
            }
            else
            {
                GD.PushError(summary);
            }
        }
        catch (System.Exception ex)
        {
            GD.PushError($"CORE_LOAD_ERROR: {ex.GetType().Name}: {ex.Message}");
        }

        IPlatformBridge bridge = new PlatformBridge();
        GD.Print($"BRIDGE_OK adapter={bridge.AdapterName} ping={bridge.Ping()}");
    }
}
