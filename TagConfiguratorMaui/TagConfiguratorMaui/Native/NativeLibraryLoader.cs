using System.Reflection;
using System.Runtime.InteropServices;

namespace TagConfiguratorMaui.Native;

internal static class NativeLibraryLoader
{
    private const string LibName = "shoplitics_ffi";

    public static void Initialize()
    {
        NativeLibrary.SetDllImportResolver(
            typeof(ShopliticsNative).Assembly,
            ResolveDllImport);
    }

    private static IntPtr ResolveDllImport(string libraryName, Assembly assembly, DllImportSearchPath? searchPath)
    {
        if (libraryName != LibName)
            return IntPtr.Zero;

        var handle = IntPtr.Zero;

        if (OperatingSystem.IsMacCatalyst() || OperatingSystem.IsMacOS())
        {
            handle = TryLoadFromPath(GetNativeLibraryPath("osx", $"lib{LibName}.dylib"));
            if (handle == IntPtr.Zero)
                NativeLibrary.TryLoad($"lib{LibName}.dylib", assembly, searchPath, out handle);
        }
        else if (OperatingSystem.IsWindows())
        {
            handle = TryLoadFromPath(GetNativeLibraryPath("win-x64", $"{LibName}.dll"));
            if (handle == IntPtr.Zero)
                NativeLibrary.TryLoad($"{LibName}.dll", assembly, searchPath, out handle);
        }

        if (handle == IntPtr.Zero)
            NativeLibrary.TryLoad(LibName, assembly, searchPath, out handle);

        return handle;
    }

    private static string GetNativeLibraryPath(string runtimeId, string fileName)
    {
        var assemblyDir = Path.GetDirectoryName(typeof(NativeLibraryLoader).Assembly.Location)
                          ?? AppContext.BaseDirectory;
        return Path.Combine(assemblyDir, "runtimes", runtimeId, "native", fileName);
    }

    private static IntPtr TryLoadFromPath(string path)
    {
        if (File.Exists(path) && NativeLibrary.TryLoad(path, out var handle))
            return handle;
        return IntPtr.Zero;
    }
}
