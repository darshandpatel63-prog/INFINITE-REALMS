namespace InfiniteRealms;

/// <summary>
/// C#-owned interface for platform-native adapters (Kotlin on Android, Swift on iOS).
/// Core gameplay rules never belong in platform adapters.
/// </summary>
public interface IPlatformBridge
{
    string AdapterName { get; }
    string Ping();
}
