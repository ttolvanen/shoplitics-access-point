using TagConfiguratorMaui.Models;

namespace TagConfiguratorMaui.Services;

public interface ITagCommunicationService
{
    bool IsConnected { get; }

    Task ConnectAsync(string port, uint baudRate);
    Task DisconnectAsync();

    Task WriteGatewayKeyAsync(EncryptionKey key);

    Task<List<DiscoveredTag>> BroadcastReadAsync(
        byte fileId, ushort offset, ushort length,
        byte compFileId, ushort compOffset,
        int flood, uint timeoutMs);

    Task<List<DiscoveredTag>> AnycastReadAsync(
        byte fileId, ushort offset, ushort length,
        byte compFileId, ushort compOffset,
        byte compType, byte compParams, byte[] compData,
        int flood, uint timeoutMs);

    Task WriteToTagAsync(string tagUid, byte fileId, ushort offset, byte[] data);

    Task SetSessionParamsAsync(byte channelId, ushort synctrainLength,
        ushort sessionTimeout, ushort dialogTimeout);
}
