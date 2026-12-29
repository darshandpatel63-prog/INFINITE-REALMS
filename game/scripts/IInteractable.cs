namespace InfiniteRealms;

public enum InteractionKind
{
    Pickup,
    Open,
    Talk,
    Repair,
    Scan,
}

/// <summary>
/// Unified interaction interface for pickups, doors/containers, NPCs, and mission props (Task 1.4).
/// </summary>
public interface IInteractable
{
    string PromptKey { get; }
    InteractionKind Kind { get; }
    void Interact(object actor);
}
