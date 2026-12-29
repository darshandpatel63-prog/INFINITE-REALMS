using Godot;

namespace InfiniteRealms;

/// <summary>
/// Persisted Settings modal/panel for Low/Balanced/High quality, sensitivity, and audio volume (Task 1.6 / G1).
/// </summary>
public partial class SettingsPanel : CanvasLayer
{
    public QualityProfile SelectedQuality => GameSettings.Current.Quality;
    public float SelectedSensitivity => GameSettings.Current.LookSensitivity;

    private PanelContainer? _card;
    private OptionButton? _qualityBtn;
    private HSlider? _sensSlider;
    private HSlider? _volSlider;
    private Button? _closeBtn;
    private Label? _sensVal;
    private Label? _volVal;

    public override void _Ready()
    {
        Layer = 20;
        BuildUi();
        SyncFromSettings();
    }

    private void BuildUi()
    {
        var backdrop = new ColorRect
        {
            Color = new Color(0.02f, 0.04f, 0.09f, 0.72f),
        };
        backdrop.SetAnchorsPreset(Control.LayoutPreset.FullRect);
        AddChild(backdrop);

        var center = new CenterContainer();
        center.SetAnchorsPreset(Control.LayoutPreset.FullRect);
        AddChild(center);

        _card = new PanelContainer { CustomMinimumSize = new Vector2(440, 320) };
        var style = new StyleBoxFlat
        {
            BgColor = new Color(0.08f, 0.12f, 0.22f, 0.96f),
            BorderColor = new Color(0.28f, 0.56f, 0.95f, 0.9f),
            BorderWidthTop = 2,
            BorderWidthBottom = 2,
            BorderWidthLeft = 2,
            BorderWidthRight = 2,
            CornerRadiusTopLeft = 10,
            CornerRadiusTopRight = 10,
            CornerRadiusBottomLeft = 10,
            CornerRadiusBottomRight = 10,
            ContentMarginLeft = 24,
            ContentMarginRight = 24,
            ContentMarginTop = 20,
            ContentMarginBottom = 20,
        };
        _card.AddThemeStyleboxOverride("panel", style);
        center.AddChild(_card);

        var vbox = new VBoxContainer();
        vbox.AddThemeConstantOverride("separation", 14);
        _card.AddChild(vbox);

        var title = new Label
        {
            Text = Localization.Get("ui.settings", "Settings"),
            HorizontalAlignment = HorizontalAlignment.Center,
        };
        title.AddThemeFontSizeOverride("font_size", 28);
        vbox.AddChild(title);

        var qRow = new HBoxContainer();
        qRow.AddChild(new Label { Text = "Graphics Quality", SizeFlagsHorizontal = Control.SizeFlags.ExpandFill });
        _qualityBtn = new OptionButton { CustomMinimumSize = new Vector2(180, 38) };
        _qualityBtn.AddItem("Low", 0);
        _qualityBtn.AddItem("Balanced", 1);
        _qualityBtn.AddItem("High", 2);
        _qualityBtn.ItemSelected += OnQualitySelected;
        qRow.AddChild(_qualityBtn);
        vbox.AddChild(qRow);

        var sHead = new HBoxContainer();
        sHead.AddChild(new Label { Text = "Look Sensitivity", SizeFlagsHorizontal = Control.SizeFlags.ExpandFill });
        _sensVal = new Label { Text = "0.003" };
        sHead.AddChild(_sensVal);
        vbox.AddChild(sHead);
        _sensSlider = new HSlider { MinValue = 0.001, MaxValue = 0.01, Step = 0.0005, Value = GameSettings.Current.LookSensitivity };
        _sensSlider.ValueChanged += OnSensChanged;
        vbox.AddChild(_sensSlider);

        var vHead = new HBoxContainer();
        vHead.AddChild(new Label { Text = "Master Volume", SizeFlagsHorizontal = Control.SizeFlags.ExpandFill });
        _volVal = new Label { Text = "80%" };
        vHead.AddChild(_volVal);
        vbox.AddChild(vHead);
        _volSlider = new HSlider { MinValue = 0.0, MaxValue = 1.0, Step = 0.05, Value = GameSettings.Current.MasterVolume };
        _volSlider.ValueChanged += OnVolChanged;
        vbox.AddChild(_volSlider);

        _closeBtn = new Button { Text = "Save & Close", CustomMinimumSize = new Vector2(0, 44) };
        _closeBtn.Pressed += OnSaveAndClose;
        vbox.AddChild(_closeBtn);
    }

    public override void _ExitTree()
    {
        if (_qualityBtn is not null) _qualityBtn.ItemSelected -= OnQualitySelected;
        if (_sensSlider is not null) _sensSlider.ValueChanged -= OnSensChanged;
        if (_volSlider is not null) _volSlider.ValueChanged -= OnVolChanged;
        if (_closeBtn is not null) _closeBtn.Pressed -= OnSaveAndClose;
    }

    public void ShowPanel()
    {
        SyncFromSettings();
        Visible = true;
    }

    public void SyncFromSettings()
    {
        if (_qualityBtn is not null) _qualityBtn.Selected = (int)GameSettings.Current.Quality;
        if (_sensSlider is not null) _sensSlider.Value = GameSettings.Current.LookSensitivity;
        if (_volSlider is not null) _volSlider.Value = GameSettings.Current.MasterVolume;
        if (_sensVal is not null) _sensVal.Text = $"{GameSettings.Current.LookSensitivity:0.0000}";
        if (_volVal is not null) _volVal.Text = $"{Mathf.RoundToInt(GameSettings.Current.MasterVolume * 100)}%";
    }

    public void ApplyValues(QualityProfile quality, float sensitivity, float volume)
    {
        GameSettings.Current.Quality = quality;
        GameSettings.Current.LookSensitivity = sensitivity;
        GameSettings.Current.MasterVolume = volume;
        GameSettings.Save();
        GameSettings.ApplyToEngine(GetViewport());
        SyncFromSettings();
    }

    private void OnQualitySelected(long index)
    {
        GameSettings.Current.Quality = (QualityProfile)(int)index;
        GameSettings.ApplyToEngine(GetViewport());
    }

    private void OnSensChanged(double value)
    {
        GameSettings.Current.LookSensitivity = (float)value;
        if (_sensVal is not null) _sensVal.Text = $"{value:0.0000}";
    }

    private void OnVolChanged(double value)
    {
        GameSettings.Current.MasterVolume = (float)value;
        if (_volVal is not null) _volVal.Text = $"{Mathf.RoundToInt(value * 100)}%";
        GameSettings.ApplyToEngine(GetViewport());
    }

    private void OnSaveAndClose()
    {
        GameSettings.Save();
        GameSettings.ApplyToEngine(GetViewport());
        Visible = false;
    }
}
