using Godot;

namespace InfiniteRealms;

/// <summary>
/// Deterministic Varuna-Minor 3D region (G1): rolling terrain heightfield + collision,
/// procedural sky/sun lighting, stylized water shader, MultiMesh rocks & alien flora,
/// and three glowing survey beacons for clear spatial landmarks.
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

    public static float SampleHeight(ulong seed, float x, float z)
    {
        // Keep central landing basin around (0, 0) gently sloped so spawn and walk tests stay clean.
        float dist = Mathf.Sqrt(x * x + z * z);
        float basin = Mathf.Clamp((dist - 18.0f) / 60.0f, 0.0f, 1.0f);
        float hills = Mathf.Sin(x * 0.022f) * Mathf.Cos(z * 0.019f) * 8.5f
                    + Mathf.Sin((x + z) * 0.011f) * 6.0f
                    + Mathf.Cos(x * 0.045f - z * 0.032f) * 2.2f;
        float seedShift = ((seed & 0xFFUL) / 255.0f) * 0.5f;
        return hills * basin + seedShift * 0.2f;
    }

    public override void _Ready()
    {
        BuildSkyAndSun();
        BuildTerrainMesh();
        BuildWaterPlane();
        PopulateRocks();
        PopulateFlora();
        BuildSurveyBeacons();
    }

    private void BuildSkyAndSun()
    {
        var skyMat = new ProceduralSkyMaterial
        {
            SkyTopColor = new Color(0.14f, 0.34f, 0.68f),
            SkyHorizonColor = new Color(0.58f, 0.74f, 0.88f),
            GroundHorizonColor = new Color(0.45f, 0.52f, 0.58f),
            GroundBottomColor = new Color(0.12f, 0.16f, 0.20f),
        };
        var env = new Godot.Environment
        {
            BackgroundMode = Godot.Environment.BGMode.Sky,
            Sky = new Sky { SkyMaterial = skyMat },
            AmbientLightSource = Godot.Environment.AmbientSource.Sky,
            AmbientLightEnergy = 0.65f,
            TonemapMode = Godot.Environment.ToneMapper.Filmic,
        };
        AddChild(new WorldEnvironment { Name = "VarunaEnv", Environment = env });

        _sun = new DirectionalLight3D
        {
            Name = "AsterSun",
            LightEnergy = 1.25f,
            LightColor = new Color(1.0f, 0.96f, 0.88f),
            ShadowEnabled = GameSettings.Current.Quality != QualityProfile.Low,
            RotationDegrees = new Vector3(-38f, 34f, 0f),
        };
        AddChild(_sun);
    }

    private void BuildTerrainMesh()
    {
        const int cells = 64;
        float half = 220.0f;
        float step = (half * 2.0f) / cells;
        var st = new SurfaceTool();
        st.Begin(Mesh.PrimitiveType.Triangles);

        for (int z = 0; z < cells; z++)
        {
            for (int x = 0; x < cells; x++)
            {
                float x0 = -half + x * step;
                float z0 = -half + z * step;
                float x1 = x0 + step;
                float z1 = z0 + step;

                var v00 = new Vector3(x0, SampleHeight(WorldSeed, x0, z0), z0);
                var v10 = new Vector3(x1, SampleHeight(WorldSeed, x1, z0), z0);
                var v01 = new Vector3(x0, SampleHeight(WorldSeed, x0, z1), z1);
                var v11 = new Vector3(x1, SampleHeight(WorldSeed, x1, z1), z1);

                st.AddVertex(v00);
                st.AddVertex(v10);
                st.AddVertex(v01);

                st.AddVertex(v10);
                st.AddVertex(v11);
                st.AddVertex(v01);
            }
        }
        st.GenerateNormals();
        var mesh = st.Commit();

        var shader = GD.Load<Shader>("res://shaders/terrain.gdshader");
        var mat = shader is not null
            ? (Material)new ShaderMaterial { Shader = shader }
            : new StandardMaterial3D { AlbedoColor = new Color(0.24f, 0.44f, 0.22f) };

        var body = new StaticBody3D { Name = "TerrainBody" };
        var mi = new MeshInstance3D { Name = "TerrainMesh", Mesh = mesh, MaterialOverride = mat };
        body.AddChild(mi);
        body.AddChild(new CollisionShape3D { Shape = mesh.CreateTrimeshShape() });
        AddChild(body);
    }

    private void BuildWaterPlane()
    {
        var water = new MeshInstance3D
        {
            Name = "OceanPlane",
            Position = new Vector3(0f, -1.6f, 0f),
            Mesh = new PlaneMesh { Size = new Vector2(RegionSizeMeters, RegionSizeMeters) },
        };
        var shader = GD.Load<Shader>("res://shaders/water.gdshader");
        if (shader is not null)
        {
            water.MaterialOverride = new ShaderMaterial { Shader = shader };
        }
        AddChild(water);
    }

    private void PopulateRocks()
    {
        var rockMesh = new SphereMesh { Radius = 1.0f, Height = 1.5f, RadialSegments = 7, Rings = 4 };
        rockMesh.Material = new StandardMaterial3D
        {
            AlbedoColor = new Color(0.42f, 0.41f, 0.39f),
            Roughness = 0.92f,
        };
        PopulateMultiMesh("Rocks", RockCount, rockMesh, 101UL, 240f, 12f);
    }

    private void PopulateFlora()
    {
        var treeMesh = new CylinderMesh { TopRadius = 0.12f, BottomRadius = 0.95f, Height = 4.2f, RadialSegments = 8 };
        treeMesh.Material = new StandardMaterial3D
        {
            AlbedoColor = new Color(0.14f, 0.38f, 0.24f),
            Roughness = 0.85f,
        };
        PopulateMultiMesh("Flora", FloraCount, treeMesh, 202UL, 220f, 10f);
    }

    private void PopulateMultiMesh(string nodeName, int count, Mesh mesh, ulong salt, float visibilityEnd, float minSpawnRadius)
    {
        var mm = new MultiMesh
        {
            TransformFormat = MultiMesh.TransformFormatEnum.Transform3D,
            InstanceCount = count,
            Mesh = mesh,
        };
        for (int i = 0; i < count; i++)
        {
            ulong h1 = CoreInterop.Mix64(WorldSeed ^ salt ^ (ulong)(i * 3 + 1));
            ulong h2 = CoreInterop.Mix64(WorldSeed ^ salt ^ (ulong)(i * 3 + 2));
            ulong h3 = CoreInterop.Mix64(WorldSeed ^ salt ^ (ulong)(i * 3 + 3));
            float x = ((h1 & 0xFFFFUL) / 65535f * 2f - 1f) * 185f;
            float z = ((h2 & 0xFFFFUL) / 65535f * 2f - 1f) * 185f;
            if (Mathf.Sqrt(x * x + z * z) < minSpawnRadius) x += minSpawnRadius * 1.4f;
            float y = SampleHeight(WorldSeed, x, z);
            if (y < -1.2f) y = -1.2f;
            float yaw = (h3 & 0xFFFFUL) / 65535f * Mathf.Tau;
            float scale = 0.7f + (((h3 >> 16) & 0xFFUL) / 255f) * 1.1f;
            var basis = new Basis(Vector3.Up, yaw).Scaled(new Vector3(scale, scale, scale));
            mm.SetInstanceTransform(i, new Transform3D(basis, new Vector3(x, y + scale * 1.2f * (nodeName == "Flora" ? 1f : 0.25f), z)));
        }
        AddChild(new MultiMeshInstance3D { Name = nodeName, Multimesh = mm, VisibilityRangeEnd = visibilityEnd });
    }

    private void BuildSurveyBeacons()
    {
        var mat = new StandardMaterial3D
        {
            AlbedoColor = new Color(0.25f, 0.9f, 1.0f),
            EmissionEnabled = true,
            Emission = new Color(0.2f, 0.85f, 1.0f),
            EmissionEnergyMultiplier = 2.0f,
        };
        Vector2[] coords = { new(-12f, -24f), new(18f, -32f), new(0f, -55f) };
        for (int i = 0; i < coords.Length; i++)
        {
            float bx = coords[i].X;
            float bz = coords[i].Y;
            float by = SampleHeight(WorldSeed, bx, bz);
            var pylon = new MeshInstance3D
            {
                Name = $"SurveyBeacon_{i + 1}",
                Position = new Vector3(bx, by + 2.5f, bz),
                Mesh = new CylinderMesh { TopRadius = 0.25f, BottomRadius = 0.45f, Height = 5.0f },
                MaterialOverride = mat,
            };
            AddChild(pylon);
        }
    }

    public override void _Process(double delta)
    {
        if (_sun is null || DayLengthSeconds <= 0f) return;
        _dayTime = (_dayTime + (float)delta) % DayLengthSeconds;
        float angle = 38f + (_dayTime / DayLengthSeconds) * 24f;
        _sun.RotationDegrees = new Vector3(-angle, 34f, 0f);
    }
}
