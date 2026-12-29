using Godot;

namespace InfiniteRealms;

/// <summary>
/// Thin C# wrapper around the authoritative Rust atomic save/load system (Task 1.7).
/// Supports 3 save slots (0..2) with backup recovery.
/// </summary>
public static class SaveManager
{
    public const int MaxSlots = 3;

    public static string GetSlotPath(int slot)
    {
        return ProjectSettings.GlobalizePath($"user://saves/slot{slot}.irsv");
    }

    public static int Save(int slot, ref CoreInterop.SaveRecordV2 record)
    {
        if (slot < 0 || slot >= MaxSlots) return CoreInterop.StatusInvalidArg;
        record.SlotId = (uint)slot;
        return CoreInterop.SaveWriteV2(GetSlotPath(slot), ref record);
    }

    public static (int Status, CoreInterop.SaveRecordV2 Record, bool UsedBackup) Load(int slot)
    {
        if (slot < 0 || slot >= MaxSlots)
        {
            return (CoreInterop.StatusInvalidArg, default, false);
        }
        int rc = CoreInterop.SaveReadV2(GetSlotPath(slot), out var rec, out int usedBak);
        return (rc, rec, usedBak != 0);
    }
}
