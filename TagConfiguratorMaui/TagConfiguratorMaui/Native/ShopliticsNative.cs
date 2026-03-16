using System.Runtime.InteropServices;

namespace TagConfiguratorMaui.Native;

internal static class ShopliticsNative
{
    private const string LibName = "shoplitics_ffi";

    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
    public delegate void TagCallback(IntPtr tagUidHex, sbyte rssi, IntPtr userData);

    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
    public delegate void BroadcastReadCallback(
        IntPtr tagUidHex, sbyte rssi, byte fileId, byte offset,
        IntPtr dataPtr, nuint dataLen, IntPtr userData);

    [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr shoplitics_connect(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string port, uint baudRate);

    [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
    public static extern void shoplitics_disconnect(IntPtr conn);

    [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int shoplitics_is_connected(IntPtr conn);

    [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int shoplitics_query_tags(IntPtr conn, TagCallback callback, IntPtr userData);

    [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int shoplitics_read_isfb(
        IntPtr conn,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string tagUid,
        byte fileId, ushort offset, ushort length,
        [Out] byte[] outData, ref nuint outDataLen);

    [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int shoplitics_write_isfb(
        IntPtr conn,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string tagUid,
        byte fileId, ushort offset,
        byte[] data, nuint dataLen);

    [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int shoplitics_write_gateway_isfb(
        IntPtr conn, byte fileId, ushort offset,
        byte[] data, nuint dataLen);

    [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int shoplitics_broadcast_read(
        IntPtr conn, byte fileId, ushort offset, ushort length,
        byte compFileId, ushort compOffset,
        int flood, uint timeoutMs,
        BroadcastReadCallback callback, IntPtr userData);

    [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int shoplitics_anycast_read(
        IntPtr conn, byte fileId, ushort offset, ushort length,
        byte compFileId, ushort compOffset,
        byte compType, byte compParams,
        byte[] compData, nuint compDataLen,
        int flood, uint timeoutMs,
        BroadcastReadCallback callback, IntPtr userData);

    [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
    public static extern int shoplitics_set_session_params(
        IntPtr conn, byte channelId, ushort synctrainLength,
        ushort sessionTimeout, ushort dialogTimeout);

    [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr shoplitics_version();
}
