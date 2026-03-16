namespace TagConfiguratorMaui.Models;

public class SessionConfiguration
{
    public byte ChannelId { get; set; } = 0x1E;
    public ushort SynctrainLength { get; set; } = 100;
    public ushort SessionTimeout { get; set; } = 220;
    public ushort DialogResponseTimeout { get; set; } = 200;
}
