using Godot;

namespace InfiniteRealms;

/// <summary>
/// Selects the native Kotlin plugin on Android or a deterministic desktop fallback.
/// </summary>
public sealed class PlatformBridge : IPlatformBridge
{
    private const string AndroidSingletonName = "InfiniteRealmsAndroid";
    private readonly GodotObject? _androidPlugin;

    public string AdapterName => _androidPlugin is not null ? "android-kotlin" : "desktop-fallback";

    public PlatformBridge()
    {
        if (OS.GetName() == "Android" && Engine.HasSingleton(AndroidSingletonName))
        {
            _androidPlugin = Engine.GetSingleton(AndroidSingletonName);
        }
    }

    public string Ping()
    {
        if (_androidPlugin is not null)
        {
            return _androidPlugin.Call("ping").AsString();
        }
        return $"DESKTOP_BRIDGE_OK os={OS.GetName()}";
    }
}
