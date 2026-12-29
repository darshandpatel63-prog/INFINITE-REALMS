using Godot;

namespace InfiniteRealms;

/// <summary>
/// Minimal Task 0.2 bootstrap node confirming Godot 4.8 .NET loads C# cleanly.
/// No gameplay logic belongs here.
/// </summary>
public partial class Boot : Node
{
    public const string BuildLabel = "INFINITE REALMS — Phase 0 Task 0.2 Boot";

    public override void _Ready()
    {
        GD.Print(BuildLabel);
    }
}
