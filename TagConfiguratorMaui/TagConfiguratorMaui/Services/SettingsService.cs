namespace TagConfiguratorMaui.Services;

public class SettingsService
{
    private const string SerialPortKey = "serial_port";
    private const string FactoryKeyKey = "factory_key";
    private const string NewKeyKey = "new_key";
    private const string ChannelKey = "channel";
    private const string SynctrainLengthKey = "synctrain_length";

    public string SerialPort
    {
        get => Preferences.Default.Get(SerialPortKey, "/dev/ttyUSB0");
        set => Preferences.Default.Set(SerialPortKey, value);
    }

    public string FactoryKey
    {
        get => Preferences.Default.Get(FactoryKeyKey, "0B1528FAE563057299D4A4A83572366C");
        set => Preferences.Default.Set(FactoryKeyKey, value);
    }

    public string NewKey
    {
        get => Preferences.Default.Get(NewKeyKey, "0B1528FAE563057299D4A4A83572366C");
        set => Preferences.Default.Set(NewKeyKey, value);
    }

    public byte Channel
    {
        get => (byte)Preferences.Default.Get(ChannelKey, 0x1E);
        set => Preferences.Default.Set(ChannelKey, (int)value);
    }

    public ushort SynctrainLength
    {
        get => (ushort)Preferences.Default.Get(SynctrainLengthKey, 100);
        set => Preferences.Default.Set(SynctrainLengthKey, (int)value);
    }
}
