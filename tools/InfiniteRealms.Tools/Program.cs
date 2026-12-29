using System.Text.Json;

namespace InfiniteRealms.Tools;

/// <summary>
/// Pure .NET 10 data validator for Infinite Realms (zero Godot SDK dependency).
/// Verifies localization keys, missions, crafting recipes, crops, and Aster system bodies.
/// </summary>
public static class Program
{
    public static int Main(string[] args)
    {
        var dataDir = args.Length > 0 ? args[0] : "data";
        if (!Directory.Exists(dataDir))
        {
            Console.Error.WriteLine($"CSHARP_TOOLS_FAIL: missing directory '{dataDir}'");
            return 1;
        }

        try
        {
            using var locDoc = LoadJson(Path.Combine(dataDir, "localization", "en.json"));
            var strings = locDoc.RootElement.GetProperty("strings");
            var locKeys = new HashSet<string>(strings.EnumerateObject().Select(p => p.Name));
            if (locKeys.Count < 10)
            {
                throw new InvalidDataException($"Too few localization keys: {locKeys.Count}");
            }

            using var recipesDoc = LoadJson(Path.Combine(dataDir, "recipes.json"));
            var items = new HashSet<string>(
                recipesDoc.RootElement.GetProperty("items").EnumerateArray().Select(e => e.GetString()!));
            var recipes = recipesDoc.RootElement.GetProperty("recipes").EnumerateArray().ToList();
            if (recipes.Count < 20)
            {
                throw new InvalidDataException($"Expected >= 20 recipes, got {recipes.Count}");
            }
            foreach (var r in recipes)
            {
                var id = r.GetProperty("id").GetString() ?? throw new InvalidDataException("recipe missing id");
                var output = r.GetProperty("output").GetString() ?? "";
                if (!items.Contains(output))
                {
                    throw new InvalidDataException($"Recipe '{id}' output '{output}' not in items list");
                }
                foreach (var inp in r.GetProperty("inputs").EnumerateObject())
                {
                    if (!items.Contains(inp.Name) || inp.Value.GetInt32() <= 0)
                    {
                        throw new InvalidDataException($"Recipe '{id}' has invalid input '{inp.Name}'");
                    }
                }
            }

            using var cropsDoc = LoadJson(Path.Combine(dataDir, "crops.json"));
            var crops = cropsDoc.RootElement.GetProperty("crops").EnumerateArray().ToList();
            if (crops.Count < 3)
            {
                throw new InvalidDataException($"Expected >= 3 crops, got {crops.Count}");
            }
            foreach (var c in crops)
            {
                var yieldItem = c.GetProperty("yield_item").GetString() ?? "";
                if (!items.Contains(yieldItem))
                {
                    throw new InvalidDataException($"Crop yield_item '{yieldItem}' not in items list");
                }
            }

            using var systemDoc = LoadJson(Path.Combine(dataDir, "solar_system_aster.json"));
            var bodies = systemDoc.RootElement.GetProperty("bodies").EnumerateArray().ToList();
            if (bodies.Count < 5)
            {
                throw new InvalidDataException($"Expected >= 5 celestial bodies, got {bodies.Count}");
            }

            var missionFiles = Directory.GetFiles(Path.Combine(dataDir, "missions"), "*.json");
            if (missionFiles.Length < 2)
            {
                throw new InvalidDataException($"Expected >= 2 missions, got {missionFiles.Length}");
            }
            foreach (var mf in missionFiles)
            {
                using var mdoc = LoadJson(mf);
                var locKey = mdoc.RootElement.GetProperty("localization_key").GetString() ?? "";
                if (!locKeys.Contains(locKey))
                {
                    throw new InvalidDataException($"Mission '{mf}' localization_key '{locKey}' missing in en.json");
                }
                if (mdoc.RootElement.GetProperty("objectives").GetArrayLength() == 0)
                {
                    throw new InvalidDataException($"Mission '{mf}' has zero objectives");
                }
            }

            Console.WriteLine(
                $"CSHARP_TOOLS_OK loc={locKeys.Count} items={items.Count} recipes={recipes.Count} crops={crops.Count} bodies={bodies.Count} missions={missionFiles.Length}");
            return 0;
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine($"CSHARP_TOOLS_FAIL: {ex.Message}");
            return 1;
        }
    }

    private static JsonDocument LoadJson(string path)
    {
        using var fs = File.OpenRead(path);
        return JsonDocument.Parse(fs);
    }
}
