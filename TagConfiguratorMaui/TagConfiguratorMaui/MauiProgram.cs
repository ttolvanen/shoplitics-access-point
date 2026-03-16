using TagConfiguratorMaui.Native;
using TagConfiguratorMaui.Services;
using TagConfiguratorMaui.ViewModels;
using TagConfiguratorMaui.Views;

namespace TagConfiguratorMaui;

public static class MauiProgram
{
    public static MauiApp CreateMauiApp()
    {
        NativeLibraryLoader.Initialize();

        var builder = MauiApp.CreateBuilder();
        builder
            .UseMauiApp<App>()
            .ConfigureFonts(fonts =>
            {
                fonts.AddFont("OpenSans-Regular.ttf", "OpenSansRegular");
                fonts.AddFont("OpenSans-Semibold.ttf", "OpenSansSemibold");
            });

        builder.Services.AddSingleton<SettingsService>();
        builder.Services.AddSingleton<ITagCommunicationService, TagCommunicationService>();
        builder.Services.AddTransient<MainViewModel>();
        builder.Services.AddTransient<MainPage>();

        return builder.Build();
    }
}
