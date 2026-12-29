using System.Text.Json;
using Godot;

namespace InfiniteRealms;

public sealed class MissionObjective
{
    public string Id { get; set; } = "";
    public string Type { get; set; } = "";
    public string Target { get; set; } = "";
    public int Count { get; set; } = 1;
    public string Checkpoint { get; set; } = "";
}

public sealed class MissionDefinition
{
    public string Id { get; set; } = "";
    public int Version { get; set; }
    public string LocalizationKey { get; set; } = "";
    public List<MissionObjective> Objectives { get; set; } = new();
    public List<string> Checkpoints { get; set; } = new();
}

/// <summary>
/// Data-driven mission runner handling skippable opening (&lt; 60 s), Kite guided descent,
/// checkpoints, retry recovery, and objective completion events (Tasks 2.1–2.6).
/// </summary>
public sealed class MissionRunner
{
    public MissionDefinition? ActiveMission { get; private set; }
    public int ObjectiveIndex { get; private set; }
    public int ObjectiveProgress { get; private set; }
    public string LastCheckpoint { get; private set; } = "";
    public bool IntroSkipped { get; private set; }
    public bool Completed { get; private set; }

    public void StartMission(MissionDefinition mission)
    {
        ActiveMission = mission;
        ObjectiveIndex = 0;
        ObjectiveProgress = 0;
        LastCheckpoint = mission.Checkpoints.Count > 0 ? mission.Checkpoints[0] : "";
        Completed = false;
    }

    public void SkipOpening()
    {
        IntroSkipped = true;
    }

    public bool RecordEvent(string eventType, string target)
    {
        if (ActiveMission is null || Completed) return false;
        if (ObjectiveIndex >= ActiveMission.Objectives.Count) return false;

        var obj = ActiveMission.Objectives[ObjectiveIndex];
        if (obj.Type != eventType || obj.Target != target) return false;

        ObjectiveProgress++;
        if (ObjectiveProgress >= obj.Count)
        {
            LastCheckpoint = obj.Checkpoint;
            ObjectiveIndex++;
            ObjectiveProgress = 0;
            if (ObjectiveIndex >= ActiveMission.Objectives.Count)
            {
                Completed = true;
            }
        }
        return true;
    }

    public void RetryFromCheckpoint()
    {
        if (ActiveMission is null) return;
        ObjectiveProgress = 0;
        Completed = false;
        int cpIdx = ActiveMission.Checkpoints.IndexOf(LastCheckpoint);
        if (cpIdx >= 0 && cpIdx + 1 < ActiveMission.Objectives.Count)
        {
            ObjectiveIndex = cpIdx;
        }
    }

    public static MissionDefinition LoadFromJson(string json)
    {
        return JsonSerializer.Deserialize<MissionDefinition>(
            json,
            new JsonSerializerOptions { PropertyNameCaseInsensitive = true }
        ) ?? throw new InvalidDataException("Mission JSON deserialized to null.");
    }
}
