using System.Collections.Generic;
using Godot;

namespace InfiniteRealms;

/// <summary>
/// Bounded chunk-streaming shell around the player with floating-origin support.
/// Chunk seeds come from the authoritative Rust core via CoreInterop.ChunkSeed.
/// </summary>
public partial class TerrainStreamer : Node3D
{
    [Export] public ulong WorldSeed { get; set; } = 20261229UL;
    [Export] public float ChunkSize { get; set; } = 64.0f;
    [Export] public int StreamRadius { get; set; } = 3;
    [Export] public double OriginShiftThreshold { get; set; } = 512.0;

    public double WorldOriginX { get; private set; }
    public double WorldOriginZ { get; private set; }
    public int ActiveChunkCount => _chunks.Count;

    private readonly Dictionary<(int X, int Z), Node3D> _chunks = new();
    private (int X, int Z)? _lastCenter;

    public void UpdateAround(Node3D? target)
    {
        if (target is null) return;

        Vector3 local = target.GlobalPosition;
        if (Mathf.Abs(local.X) > OriginShiftThreshold || Mathf.Abs(local.Z) > OriginShiftThreshold)
        {
            ShiftOrigin(local.X, local.Z, target);
            local = target.GlobalPosition;
        }

        double wx = WorldOriginX + local.X;
        double wz = WorldOriginZ + local.Z;
        var center = (Mathf.FloorToInt((float)(wx / ChunkSize)), Mathf.FloorToInt((float)(wz / ChunkSize)));
        if (_lastCenter == center) return;
        _lastCenter = center;

        var wanted = new HashSet<(int X, int Z)>();
        for (int dz = -StreamRadius; dz <= StreamRadius; dz++)
        {
            for (int dx = -StreamRadius; dx <= StreamRadius; dx++)
            {
                var key = (center.Item1 + dx, center.Item2 + dz);
                wanted.Add(key);
                if (!_chunks.ContainsKey(key))
                {
                    SpawnChunk(key.Item1, key.Item2);
                }
            }
        }

        var remove = new List<(int X, int Z)>();
        foreach (var kv in _chunks)
        {
            if (!wanted.Contains(kv.Key))
            {
                remove.Add(kv.Key);
            }
        }
        foreach (var key in remove)
        {
            _chunks[key].QueueFree();
            _chunks.Remove(key);
        }
    }

    private void ShiftOrigin(double dx, double dz, Node3D target)
    {
        WorldOriginX += dx;
        WorldOriginZ += dz;
        var shift = new Vector3((float)dx, 0f, (float)dz);
        target.GlobalPosition -= shift;
        foreach (var node in _chunks.Values)
        {
            node.Position -= shift;
        }
    }

    private void SpawnChunk(int cx, int cz)
    {
        ulong seed = CoreInterop.ChunkSeed(WorldSeed, cx, cz);
        var holder = new MeshInstance3D
        {
            Name = $"Chunk_{cx}_{cz}",
            Position = new Vector3(
                (float)(cx * (double)ChunkSize - WorldOriginX),
                0f,
                (float)(cz * (double)ChunkSize - WorldOriginZ)
            ),
            Mesh = new PlaneMesh
            {
                Size = new Vector2(ChunkSize, ChunkSize),
                SubdivideWidth = 8,
                SubdivideDepth = 8,
            },
        };
        holder.SetMeta("chunk_seed", seed.ToString());
        AddChild(holder);
        _chunks[(cx, cz)] = holder;
    }
}
