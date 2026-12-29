using System.Runtime.InteropServices;

namespace InfiniteRealms;

/// <summary>
/// P/Invoke boundary into the authoritative Rust core via the C ABI defined in
/// <c>core/include/infinite_realms_core.h</c>.
/// Keep this class thin: no game rules may be duplicated in C#.
/// </summary>
public static partial class CoreInterop
{
    public const string NativeLibName = "infinite_realms_core";
    public const uint ExpectedAbiVersion = 1;

    public const int StatusOk = 0;
    public const int StatusNullPtr = 1;
    public const int StatusInvalidArg = 2;
    public const int StatusIoError = 3;
    public const int StatusCorruptData = 4;
    public const int StatusUnsupportedVersion = 5;
    public const int StatusPanic = 99;

    [DllImport(NativeLibName, CallingConvention = CallingConvention.Cdecl, EntryPoint = "ir_core_abi_version")]
    public static extern uint AbiVersion();

    [DllImport(NativeLibName, CallingConvention = CallingConvention.Cdecl, EntryPoint = "ir_core_mix64")]
    public static extern ulong Mix64(ulong value);

    [DllImport(NativeLibName, CallingConvention = CallingConvention.Cdecl, EntryPoint = "ir_core_chunk_seed")]
    public static extern ulong ChunkSeed(ulong worldSeed, int chunkX, int chunkZ);

    [DllImport(NativeLibName, CallingConvention = CallingConvention.Cdecl, EntryPoint = "ir_core_health_check")]
    public static extern int HealthCheckRaw(ulong seed, out ulong outToken);

    [StructLayout(LayoutKind.Sequential)]
    public struct SaveRecordV2
    {
        public ulong WorldSeed;
        public uint SlotId;
        public float PosX;
        public float PosY;
        public float PosZ;
        public float Health;
        public float Stamina;
        public float PlaytimeSec;
        public float Oxygen;
        public float TemperatureC;
        public uint BodyId;
        public uint Flags;
    }

    [DllImport(NativeLibName, CallingConvention = CallingConvention.Cdecl, EntryPoint = "ir_save_schema_version")]
    public static extern uint SaveSchemaVersion();

    [DllImport(NativeLibName, CallingConvention = CallingConvention.Cdecl, EntryPoint = "ir_save_write_v2")]
    public static extern int SaveWriteV2([MarshalAs(UnmanagedType.LPUTF8Str)] string pathUtf8, ref SaveRecordV2 record);

    [DllImport(NativeLibName, CallingConvention = CallingConvention.Cdecl, EntryPoint = "ir_save_read_v2")]
    public static extern int SaveReadV2([MarshalAs(UnmanagedType.LPUTF8Str)] string pathUtf8, out SaveRecordV2 outRecord, out int outUsedBackup);

    [StructLayout(LayoutKind.Sequential)]
    public struct MoveInput
    {
        public float MoveMagnitude;
        public byte Sprint;
        public byte Crouch;
        public byte Jump;
        public byte Grounded;
        public byte InWater;
        public byte OnLadder;
        public float VerticalVel;
        public float Dt;
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct MoveOutput
    {
        public uint State;
        public float SpeedMs;
        public float Stamina;
        public float JumpImpulse;
    }

    [DllImport(NativeLibName, CallingConvention = CallingConvention.Cdecl, EntryPoint = "ir_move_step")]
    public static extern MoveOutput MoveStep(uint currentState, float stamina, MoveInput input);

    public static (bool Ok, string Summary) RunSelfCheck()
    {
        uint abi = AbiVersion();
        int rc = HealthCheckRaw(42UL, out ulong token);
        ulong seed = ChunkSeed(12345UL, 3, -7);
        bool ok = abi == ExpectedAbiVersion && rc == StatusOk && token != 0UL && seed != 0UL;
        string summary = $"CORE_{(ok ? "OK" : "FAIL")} abi={abi} rc={rc} health={token} seed={seed}";
        return (ok, summary);
    }
}
