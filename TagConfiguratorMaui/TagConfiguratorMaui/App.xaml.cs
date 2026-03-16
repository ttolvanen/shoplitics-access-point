namespace TagConfiguratorMaui;

public partial class App : Application
{
    public App()
    {
        InitializeComponent();
    }

    protected override Window CreateWindow(IActivationState? activationState)
    {
        var window = new Window(new AppShell())
        {
            Title = "Shoplitics Tag Configurator",
            Width = 1000,
            Height = 600,
            MinimumWidth = 800,
            MinimumHeight = 500
        };

        return window;
    }
}
