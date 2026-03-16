namespace TagConfiguratorMaui.Models;

public class DiscoveredTag
{
    public string Uid { get; init; } = string.Empty;
    public sbyte Rssi { get; init; }
    public byte FileId { get; init; }
    public byte[] FileData { get; init; } = Array.Empty<byte>();

    public string DisplayText => $"{Uid} (RSSI: {Rssi})";

    public string FileDataHex => BitConverter.ToString(FileData).Replace("-", " ");
}
