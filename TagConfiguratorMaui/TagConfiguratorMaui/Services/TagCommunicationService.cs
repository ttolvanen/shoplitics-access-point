using System.Runtime.InteropServices;
using TagConfiguratorMaui.Models;
using TagConfiguratorMaui.Native;

namespace TagConfiguratorMaui.Services;

public class TagCommunicationService : ITagCommunicationService, IDisposable
{
    private IntPtr _connection = IntPtr.Zero;
    private readonly object _lock = new();

    public bool IsConnected
    {
        get
        {
            lock (_lock)
            {
                return _connection != IntPtr.Zero
                       && ShopliticsNative.shoplitics_is_connected(_connection) != 0;
            }
        }
    }

    public Task ConnectAsync(string port, uint baudRate)
    {
        return Task.Run(() =>
        {
            lock (_lock)
            {
                if (_connection != IntPtr.Zero)
                    ShopliticsNative.shoplitics_disconnect(_connection);

                _connection = ShopliticsNative.shoplitics_connect(port, baudRate);
                if (_connection == IntPtr.Zero)
                    throw new InvalidOperationException($"Failed to connect to {port} at {baudRate} baud.");
            }
        });
    }

    public Task DisconnectAsync()
    {
        return Task.Run(() =>
        {
            lock (_lock)
            {
                if (_connection != IntPtr.Zero)
                {
                    ShopliticsNative.shoplitics_disconnect(_connection);
                    _connection = IntPtr.Zero;
                }
            }
        });
    }

    public Task WriteGatewayKeyAsync(EncryptionKey key)
    {
        return Task.Run(() =>
        {
            lock (_lock)
            {
                EnsureConnected();
                var data = key.ToBytes();
                var result = ShopliticsNative.shoplitics_write_gateway_isfb(
                    _connection, 0x0F, 0, data, (nuint)data.Length);
                if (result != 0)
                    throw new InvalidOperationException($"Failed to write gateway key, error code: {result}");
            }
        });
    }

    public Task<List<DiscoveredTag>> BroadcastReadAsync(
        byte fileId, ushort offset, ushort length,
        byte compFileId, ushort compOffset,
        int flood, uint timeoutMs)
    {
        return Task.Run(() =>
        {
            lock (_lock)
            {
                EnsureConnected();
                var tags = new List<DiscoveredTag>();

                ShopliticsNative.BroadcastReadCallback callback = (tagUidPtr, rssi, fId, fOffset, dataPtr, dataLen, _) =>
                {
                    var uid = Marshal.PtrToStringUTF8(tagUidPtr) ?? string.Empty;
                    var fileData = new byte[(int)dataLen];
                    if (dataLen > 0)
                        Marshal.Copy(dataPtr, fileData, 0, (int)dataLen);

                    tags.Add(new DiscoveredTag
                    {
                        Uid = uid,
                        Rssi = rssi,
                        FileId = fId,
                        FileData = fileData
                    });
                };

                var pinnedCallback = GCHandle.Alloc(callback);
                try
                {
                    var result = ShopliticsNative.shoplitics_broadcast_read(
                        _connection, fileId, offset, length,
                        compFileId, compOffset, flood, timeoutMs,
                        callback, IntPtr.Zero);

                    if (result != 0)
                        throw new InvalidOperationException($"Broadcast read failed, error code: {result}");
                }
                finally
                {
                    pinnedCallback.Free();
                }

                return tags;
            }
        });
    }

    public Task<List<DiscoveredTag>> AnycastReadAsync(
        byte fileId, ushort offset, ushort length,
        byte compFileId, ushort compOffset,
        byte compType, byte compParams, byte[] compData,
        int flood, uint timeoutMs)
    {
        return Task.Run(() =>
        {
            lock (_lock)
            {
                EnsureConnected();
                var tags = new List<DiscoveredTag>();

                ShopliticsNative.BroadcastReadCallback callback = (tagUidPtr, rssi, fId, fOffset, dataPtr, dataLen, _) =>
                {
                    var uid = Marshal.PtrToStringUTF8(tagUidPtr) ?? string.Empty;
                    var fileData = new byte[(int)dataLen];
                    if (dataLen > 0)
                        Marshal.Copy(dataPtr, fileData, 0, (int)dataLen);

                    tags.Add(new DiscoveredTag
                    {
                        Uid = uid,
                        Rssi = rssi,
                        FileId = fId,
                        FileData = fileData
                    });
                };

                var pinnedCallback = GCHandle.Alloc(callback);
                try
                {
                    var result = ShopliticsNative.shoplitics_anycast_read(
                        _connection, fileId, offset, length,
                        compFileId, compOffset,
                        compType, compParams, compData, (nuint)compData.Length,
                        flood, timeoutMs,
                        callback, IntPtr.Zero);

                    if (result != 0)
                        throw new InvalidOperationException($"Anycast read failed, error code: {result}");
                }
                finally
                {
                    pinnedCallback.Free();
                }

                return tags;
            }
        });
    }

    public Task WriteToTagAsync(string tagUid, byte fileId, ushort offset, byte[] data)
    {
        return Task.Run(() =>
        {
            lock (_lock)
            {
                EnsureConnected();
                var result = ShopliticsNative.shoplitics_write_isfb(
                    _connection, tagUid, fileId, offset, data, (nuint)data.Length);
                if (result != 0)
                    throw new InvalidOperationException($"Failed to write to tag {tagUid}, error code: {result}");
            }
        });
    }

    public Task SetSessionParamsAsync(byte channelId, ushort synctrainLength,
        ushort sessionTimeout, ushort dialogTimeout)
    {
        return Task.Run(() =>
        {
            lock (_lock)
            {
                EnsureConnected();
                var result = ShopliticsNative.shoplitics_set_session_params(
                    _connection, channelId, synctrainLength, sessionTimeout, dialogTimeout);
                if (result != 0)
                    throw new InvalidOperationException($"Failed to set session params, error code: {result}");
            }
        });
    }

    private void EnsureConnected()
    {
        if (_connection == IntPtr.Zero)
            throw new InvalidOperationException("Not connected to device.");
    }

    public void Dispose()
    {
        lock (_lock)
        {
            if (_connection != IntPtr.Zero)
            {
                ShopliticsNative.shoplitics_disconnect(_connection);
                _connection = IntPtr.Zero;
            }
        }
        GC.SuppressFinalize(this);
    }
}
