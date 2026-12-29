using Godot;

namespace InfiniteRealms;

/// <summary>
/// Scripted in-game autotest and screenshot capture harness (Gate F0+).
/// Triggered via user CLI arguments: <c>-- --autotest=&lt;mode&gt; --screenshot-dir=&lt;dir&gt;</c>.
/// Drives the real scene tree and writes PNG screenshots verified in CI.
/// </summary>
public partial class AutoTestHarness : Node
{
    public string Mode { get; private set; } = "";
    public string ScreenshotDir { get; private set; } = "user://screenshots";

    public static (bool Enabled, string Mode, string ScreenshotDir) ParseArgs()
    {
        string mode = "";
        string dir = ProjectSettings.GlobalizePath("user://screenshots");
        foreach (string arg in OS.GetCmdlineUserArgs())
        {
            if (arg.StartsWith("--autotest="))
            {
                mode = arg["--autotest=".Length..].Trim().ToLowerInvariant();
            }
            else if (arg.StartsWith("--screenshot-dir="))
            {
                dir = arg["--screenshot-dir=".Length..].Trim();
            }
        }
        return (!string.IsNullOrEmpty(mode), mode, dir);
    }

    public void Configure(string mode, string screenshotDir)
    {
        Mode = mode;
        ScreenshotDir = screenshotDir;
        DirAccess.MakeDirRecursiveAbsolute(ScreenshotDir);
    }

    public async System.Threading.Tasks.Task WaitFramesAsync(int count)
    {
        for (int i = 0; i < count; i++)
        {
            await ToSignal(GetTree(), SceneTree.SignalName.ProcessFrame);
        }
    }

    public async System.Threading.Tasks.Task<string> CaptureAsync(string fileName)
    {
        await WaitFramesAsync(4);
        var tex = GetViewport().GetTexture();
        if (tex is null)
        {
            throw new System.InvalidOperationException($"Viewport texture is null when capturing {fileName}");
        }
        using var img = tex.GetImage();
        if (img is null || img.GetWidth() < 320 || img.GetHeight() < 200)
        {
            throw new System.InvalidOperationException($"Captured image invalid for {fileName}");
        }
        string fullPath = System.IO.Path.Combine(ScreenshotDir, fileName);
        Error err = img.SavePng(fullPath);
        if (err != Error.Ok)
        {
            throw new System.InvalidOperationException($"SavePng failed ({err}) for {fullPath}");
        }
        GD.Print($"AUTOTEST_SHOT {fullPath} {img.GetWidth()}x{img.GetHeight()}");
        return fullPath;
    }

    public void AssertTrue(bool cond, string message)
    {
        if (!cond)
        {
            GD.PushError($"AUTOTEST_FAIL: {message}");
            GetTree().Quit(1);
            throw new System.InvalidOperationException(message);
        }
        GD.Print($"AUTOTEST_CHECK_OK: {message}");
    }

    public void Pass(string summary)
    {
        GD.Print($"AUTOTEST_PASS [{Mode}]: {summary}");
        GetTree().Quit(0);
    }
}
