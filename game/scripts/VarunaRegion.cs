using Godot;

namespace InfiniteRealms;

/// <summary>
/// Deterministic 1 km² Varuna-Minor test region (Task 1.5) using GPU MultiMesh instancing
/// for rocks/flora, stylized water plane, LOD visibility ranges, and a rotating sun cycle.
/// </summary>
public partial class VarunaRegion : Node3D
{
    [Export] public ulong WorldSeed { get; set; } = 20261229UL;
    [Export] public float RegionSizeMeters { get; set; } = 1024.0f;
    [Export] public int RockCount { get; set; } = 180;
    [Export] public int FloraCount { get; set; } = 320;
    [Export] public float DayLengthSeconds { get; set; } = 600.0f;

    private DirectionalLight3D? _sun;
    private float _dayTime;

    public override void _Ready()
    {
        BuildSunAndWater();
        PopulateMultiMesh("Rocks", RockCount, new BoxMesh { Size = new Vector3(2.2f, 1.4f, 2.0f) }, 101UL, 220f);
        PopulateMultiMesh("Flora", FloraCount, new CylinderMesh { TopRadius = 0.2f, BottomRadius = 0.55f, Height = 3.6f }, 202UL, 180f);
    }

    private void BuildSunAndWater()
    {
        _sun = new DirectionalLight3D
        {
            Name = "AsterSun",
            ShadowEnabled = GameSettings.Current.Quality != QualityProfile.Low,
            RotationDegrees = new Vector3(-38f, 32f, 0f),
        };
        AddChild(_sun);

        var water = new MeshInstance3D
        {
            Name = "OceanPlane",
            Position = new Vector3(0f, -1.2f, 0f),
            Mesh = new PlaneMesh { Size = new Vector2(RegionSizeMeters, RegionSizeMeters) },
        };
        var shader = GD.Load<Shader>("res://shaders/water.gdshader");
        if (shader is not null)
        {
            water.MaterialOverride = new ShaderMaterial { Shader = shader };
        }
        AddChild(water);
    }

    private void PopulateMultiMesh(string nodeName, int count, Mesh mesh, ulong salt, float visibilityEnd)
    {
        var mm = new MultiMesh
        {
            TransformFormat = MultiMesh.TransformFormatEnum.Transform3D,
            InstanceCount = count,
            Mesh = mesh,
        };
        float half = RegionSizeMeters * 0.45f;
        for (int i = 0; i < count; i++)
        {
            ulong h1 = CoreInterop.Mix64(WorldSeed ^ salt ^ (ulong)(i * 3 + 1));
            ulong h2 = CoreInterop.Mix64(WorldSeed ^ salt ^ (ulong)(i * 3 + 2));
            ulong h3 = CoreInterop.Mix64(WorldSeed ^ salt ^ (ulong)(i * 3 + 3));
            float x = ((h1 & 0xFFFFUL) / 65535f * 2f - 1f) * half;
            float z = ((h2 & 0xFFFFUL) / 65535f * 2f - 1f) * half;
            float yaw = (h3 & 0xFFFFUL) / 65535f * Mathf.Tau;
            float scale = 0.7f + (((h3 >> 16) & 0xFFUL) / 255f) * 0.9f;
            var basis = new Basis(Vector3.Up, yaw).Scaled(new Vector3(scale, scale, scale));
            mm.SetInstanceTransform(i, new Transform3D(basis, new Vector3(x, 0f, z)));
        }
        var instance = new MultiMeshInstance3D
        {
            Name = nodeName,
            Multimesh = mm,
            VisibilityRangeEnd = visibilityEnd,
        };
        AddChild(instance);
    }

    public override void _Process(double delta)
    {
        if (_sun is null || DayLengthSeconds <= 0f) return;
        _dayTime = (_dayTime + (float)delta) % DayLengthSeconds;
        float angle = (_dayTime / DayLengthSeconds) * 360f;
        _sun.RotationDegrees = new Vector3(-angle, 32f, 0f);
    }
}
