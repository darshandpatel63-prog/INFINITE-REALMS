using System.Collections.Generic;
using System.Text.Json;
using Godot;

namespace InfiniteRealms;

/// <summary>
/// Loads English localization strings bundled inside res://localization/en.json.
/// </summary>
public static class Localization
{
    private const string Path = "res://localization/en.json";
    private static Dictionary<string, string>? _strings;

    private static void EnsureLoaded()
    {
        if (_strings is not null) return;
        _strings = new Dictionary<string, string>();
        if (!Godot.FileAccess.FileExists(Path)) return;
        using var f = Godot.FileAccess.Open(Path, Godot.FileAccess.ModeFlags.Read);
        if (f is null) return;
        using var doc = JsonDocument.Parse(f.GetAsText());
        if (doc.RootElement.TryGetProperty("strings", out var obj))
        {
            foreach (var prop in obj.EnumerateObject())
            {
                _strings[prop.Name] = prop.Value.GetString() ?? prop.Name;
            }
        }
    }

    public static string Get(string key, string fallback = "")
    {
        EnsureLoaded();
        if (_strings is not null && _strings.TryGetValue(key, out var val))
        {
            return val;
        }
        return string.IsNullOrEmpty(fallback) ? key : fallback;
    }
}
