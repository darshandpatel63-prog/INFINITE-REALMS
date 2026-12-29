using System.Text.Json;
using Godot;

namespace InfiniteRealms;

public enum QualityProfile
{
    Low = 0,
    Balanced = 1,
    High = 2,
}

public sealed class SettingsData
{
    public QualityProfile Quality { get; set; } = QualityProfile.Balanced;
    public float LookSensitivity { get; set; } = 0.003f;
    public float MasterVolume { get; set; } = 0.8f;
    public float TouchAimAssist { get; set; } = 0.5f;
    public bool OnboardingHints { get; set; } = true;
    public bool ColorSafeMarkers { get; set; } = false;
    public float TextScale { get; set; } = 1.0f;
}

/// <summary>
/// Persisted quality, input, audio, and accessibility settings (Tasks 1.6, 2.6, 4.7).
/// </summary>
public static class GameSettings
{
    private const string SettingsPath = "user://settings.json";
    public static SettingsData Current { get; private set; } = new();

    public static void Load()
    {
        if (!Godot.FileAccess.FileExists(SettingsPath))
        {
            Current = new SettingsData();
            return;
        }
        using var file = Godot.FileAccess.Open(SettingsPath, Godot.FileAccess.ModeFlags.Read);
        if (file is null)
        {
            Current = new SettingsData();
            return;
        }
        try
        {
            Current = JsonSerializer.Deserialize<SettingsData>(file.GetAsText()) ?? new SettingsData();
        }
        catch (JsonException ex)
        {
            GD.PushWarning($"Settings JSON unreadable, keeping defaults: {ex.Message}");
            Current = new SettingsData();
        }
    }

    public static void Save()
    {
        using var file = Godot.FileAccess.Open(SettingsPath, Godot.FileAccess.ModeFlags.Write);
        if (file is null) return;
        string json = JsonSerializer.Serialize(Current, new JsonSerializerOptions { WriteIndented = true });
        file.StoreString(json);
    }

    public static void ApplyToEngine(Viewport? viewport)
    {
        float volDb = Current.MasterVolume <= 0.001f ? -80f : Mathf.LinearToDb(Mathf.Clamp(Current.MasterVolume, 0f, 1f));
        AudioServer.SetBusVolumeDb(0, volDb);

        if (viewport is not null)
        {
            viewport.Scaling3DScale = Current.Quality switch
            {
                QualityProfile.Low => 0.7f,
                QualityProfile.Balanced => 0.85f,
                _ => 1.0f,
            };
        }
    }
}
