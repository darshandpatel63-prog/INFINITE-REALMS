using Godot;

namespace InfiniteRealms;

/// <summary>
/// Debug-only performance overlay (FPS, frame time ms, static memory MB) — Task 1.8.
/// </summary>
public partial class DebugOverlay : CanvasLayer
{
#if DEBUG
    private Label? _label;

    public override void _Ready()
    {
        _label = new Label
        {
            Position = new Vector2(12, 12),
            Visible = true,
        };
        AddChild(_label);
    }

    public override void _UnhandledInput(InputEvent @event)
    {
        if (_label is not null && @event is InputEventKey k && k.Pressed && !k.Echo && k.Keycode == Key.F3)
        {
            _label.Visible = !_label.Visible;
        }
    }

    public override void _Process(double delta)
    {
        if (_label is null || !_label.Visible) return;
        double fps = Engine.GetFramesPerSecond();
        double frameMs = delta * 1000.0;
        double memMb = Performance.GetMonitor(Performance.Monitor.MemoryStatic) / (1024.0 * 1024.0);
        _label.Text = $"FPS: {fps:0} | Frame: {frameMs:0.0} ms | Mem: {memMb:0.0} MB";
    }
#endif
}
