using System.Collections.ObjectModel;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using TagConfiguratorMaui.Models;
using TagConfiguratorMaui.Services;

namespace TagConfiguratorMaui.ViewModels;

public partial class MainViewModel : ObservableObject
{
    private readonly ITagCommunicationService _communicationService;
    private readonly SettingsService _settings;

    [ObservableProperty]
    [NotifyCanExecuteChangedFor(nameof(ConnectCommand))]
    private string _serialPort;

    [ObservableProperty]
    private uint _baudRate = 921600;

    [ObservableProperty]
    [NotifyCanExecuteChangedFor(nameof(ConnectCommand))]
    [NotifyCanExecuteChangedFor(nameof(DisconnectCommand))]
    [NotifyCanExecuteChangedFor(nameof(SearchTagsCommand))]
    [NotifyCanExecuteChangedFor(nameof(UpdateTimeCommand))]
    [NotifyCanExecuteChangedFor(nameof(UpdateKeyCommand))]
    [NotifyCanExecuteChangedFor(nameof(SetModeCommand))]
    private bool _isConnected;

    [ObservableProperty]
    [NotifyCanExecuteChangedFor(nameof(ConnectCommand))]
    [NotifyCanExecuteChangedFor(nameof(DisconnectCommand))]
    [NotifyCanExecuteChangedFor(nameof(SearchTagsCommand))]
    [NotifyCanExecuteChangedFor(nameof(UpdateTimeCommand))]
    [NotifyCanExecuteChangedFor(nameof(UpdateKeyCommand))]
    [NotifyCanExecuteChangedFor(nameof(SetModeCommand))]
    private bool _isBusy;

    [ObservableProperty]
    private string _factoryKeyText;

    [ObservableProperty]
    private string _newKeyText;

    [ObservableProperty]
    private bool _editKeysEnabled = true;

    [ObservableProperty]
    private string _channelText;

    [ObservableProperty]
    private ushort _synctrainLength;

    [ObservableProperty]
    private bool _useTimeFilter;

    [ObservableProperty]
    [NotifyCanExecuteChangedFor(nameof(UpdateTimeCommand))]
    [NotifyCanExecuteChangedFor(nameof(UpdateKeyCommand))]
    [NotifyCanExecuteChangedFor(nameof(SetModeCommand))]
    private DiscoveredTag? _selectedTag;

    [ObservableProperty]
    private TagMode _selectedMode = TagMode.Mode1;

    public ObservableCollection<DiscoveredTag> FactoryKeyTags { get; } = new();
    public ObservableCollection<DiscoveredTag> NewKeyTags { get; } = new();
    public ObservableCollection<string> OutputLog { get; } = new();

    public List<TagMode> AvailableModes { get; } = new()
    {
        TagMode.Mode1,
        TagMode.Mode2,
        TagMode.Mode3
    };

    public MainViewModel(ITagCommunicationService communicationService, SettingsService settings)
    {
        _communicationService = communicationService;
        _settings = settings;

        _serialPort = _settings.SerialPort;
        _factoryKeyText = _settings.FactoryKey;
        _newKeyText = _settings.NewKey;
        _channelText = _settings.Channel.ToString("X2");
        _synctrainLength = _settings.SynctrainLength;
    }

    private void Log(string message)
    {
        var entry = $"{DateTime.Now:HH:mm:ss}: {message}";
        MainThread.BeginInvokeOnMainThread(() => OutputLog.Add(entry));
    }

    private void SaveSettings()
    {
        _settings.SerialPort = SerialPort;
        _settings.FactoryKey = FactoryKeyText;
        _settings.NewKey = NewKeyText;
        if (byte.TryParse(ChannelText, System.Globalization.NumberStyles.HexNumber, null, out var ch))
            _settings.Channel = ch;
        _settings.SynctrainLength = SynctrainLength;
    }

    private byte ParseChannel()
    {
        if (byte.TryParse(ChannelText, System.Globalization.NumberStyles.HexNumber, null, out var ch))
            return ch;
        return 0x1E;
    }

    [RelayCommand(CanExecute = nameof(CanConnect))]
    private async Task ConnectAsync()
    {
        IsBusy = true;
        try
        {
            SaveSettings();
            Log($"Connecting to {SerialPort} at {BaudRate} baud...");
            await _communicationService.ConnectAsync(SerialPort, BaudRate);
            IsConnected = _communicationService.IsConnected;
            Log(IsConnected ? "Connected." : "Connection failed.");
        }
        catch (Exception ex)
        {
            Log($"Connection error: {ex.Message}");
            IsConnected = false;
        }
        finally
        {
            IsBusy = false;
        }
    }

    private bool CanConnect() => !IsBusy && !IsConnected && !string.IsNullOrWhiteSpace(SerialPort);

    [RelayCommand(CanExecute = nameof(CanDisconnect))]
    private async Task DisconnectAsync()
    {
        IsBusy = true;
        try
        {
            Log("Disconnecting...");
            await _communicationService.DisconnectAsync();
            IsConnected = false;
            Log("Disconnected.");
        }
        catch (Exception ex)
        {
            Log($"Disconnect error: {ex.Message}");
        }
        finally
        {
            IsBusy = false;
        }
    }

    private bool CanDisconnect() => !IsBusy && IsConnected;

    [RelayCommand(CanExecute = nameof(CanSearchTags))]
    private async Task SearchTagsAsync()
    {
        IsBusy = true;
        try
        {
            SaveSettings();

            if (!EncryptionKey.TryCreate(FactoryKeyText, out var factoryKey))
            {
                Log("Invalid factory key. Must be 32 hex characters.");
                return;
            }

            if (!EncryptionKey.TryCreate(NewKeyText, out var newKey))
            {
                Log("Invalid new key. Must be 32 hex characters.");
                return;
            }

            var channel = ParseChannel();
            var queryTimeout = (uint)(1000 + SynctrainLength);

            MainThread.BeginInvokeOnMainThread(() =>
            {
                FactoryKeyTags.Clear();
                NewKeyTags.Clear();
                SelectedTag = null;
            });

            // Step 1: Set session params for search
            Log("Setting session parameters...");
            await _communicationService.SetSessionParamsAsync(channel, SynctrainLength, 220, 200);

            // Step 2: Write factory key to gateway
            Log("Writing factory key to gateway...");
            await _communicationService.WriteGatewayKeyAsync(factoryKey!);

            // Step 3: Broadcast/anycast read with factory key
            Log("Searching for tags with factory key...");
            List<DiscoveredTag> factoryTags;

            if (UseTimeFilter)
            {
                var timeData = GetUtcTimeBytes(addSeconds: 600);
                factoryTags = await _communicationService.AnycastReadAsync(
                    0xD2, 0, 2, 0x03, 0, 0x20, 0x04, timeData, 1, queryTimeout);
            }
            else
            {
                factoryTags = await _communicationService.BroadcastReadAsync(
                    0xD2, 0, 2, 0x03, 0, 1, queryTimeout);
            }

            MainThread.BeginInvokeOnMainThread(() =>
            {
                foreach (var tag in factoryTags)
                    FactoryKeyTags.Add(tag);
            });
            Log($"Found {factoryTags.Count} tag(s) with factory key.");

            // Step 4: Wait between searches
            await Task.Delay((int)queryTimeout);

            // Step 5: Write new key to gateway
            Log("Writing new key to gateway...");
            await _communicationService.WriteGatewayKeyAsync(newKey!);

            // Step 6: Broadcast/anycast read with new key
            Log("Searching for tags with new key...");
            List<DiscoveredTag> newTags;

            if (UseTimeFilter)
            {
                var timeData = GetUtcTimeBytes(addSeconds: 600);
                newTags = await _communicationService.AnycastReadAsync(
                    0xD2, 0, 2, 0x03, 0, 0x20, 0x04, timeData, 1, queryTimeout);
            }
            else
            {
                newTags = await _communicationService.BroadcastReadAsync(
                    0xD2, 0, 2, 0x03, 0, 1, queryTimeout);
            }

            MainThread.BeginInvokeOnMainThread(() =>
            {
                foreach (var tag in newTags)
                    NewKeyTags.Add(tag);
            });
            Log($"Found {newTags.Count} tag(s) with new key.");
            Log("Tag search complete.");
        }
        catch (Exception ex)
        {
            Log($"Search error: {ex.Message}");
        }
        finally
        {
            IsBusy = false;
        }
    }

    private bool CanSearchTags() => !IsBusy && IsConnected;

    [RelayCommand(CanExecute = nameof(CanPerformTagAction))]
    private async Task UpdateTimeAsync()
    {
        IsBusy = true;
        try
        {
            if (!EncryptionKey.TryCreate(FactoryKeyText, out var factoryKey))
            {
                Log("Invalid factory key.");
                return;
            }

            var channel = ParseChannel();

            Log($"Preparing to update time on tag {SelectedTag!.Uid}...");
            await _communicationService.SetSessionParamsAsync(channel, SynctrainLength, 440, 400);
            await _communicationService.WriteGatewayKeyAsync(factoryKey!);

            var timeBytes = GetUtcTimeBytes();
            Log($"Writing UTC time to tag {SelectedTag.Uid}...");
            await _communicationService.WriteToTagAsync(SelectedTag.Uid, 0x03, 0, timeBytes);
            Log("Time updated successfully.");
        }
        catch (Exception ex)
        {
            Log($"Update time error: {ex.Message}");
        }
        finally
        {
            IsBusy = false;
        }
    }

    [RelayCommand(CanExecute = nameof(CanPerformTagAction))]
    private async Task UpdateKeyAsync()
    {
        IsBusy = true;
        try
        {
            if (!EncryptionKey.TryCreate(FactoryKeyText, out var factoryKey))
            {
                Log("Invalid factory key.");
                return;
            }

            if (!EncryptionKey.TryCreate(NewKeyText, out var newKey))
            {
                Log("Invalid new key.");
                return;
            }

            var channel = ParseChannel();

            Log($"Preparing to update key on tag {SelectedTag!.Uid}...");
            await _communicationService.SetSessionParamsAsync(channel, SynctrainLength, 440, 400);
            await _communicationService.WriteGatewayKeyAsync(factoryKey!);

            var keyBytes = newKey!.ToBytes();
            Log($"Writing new key to tag {SelectedTag.Uid}...");
            await _communicationService.WriteToTagAsync(SelectedTag.Uid, 0x0F, 0, keyBytes);
            Log("Key updated successfully.");
        }
        catch (Exception ex)
        {
            Log($"Update key error: {ex.Message}");
        }
        finally
        {
            IsBusy = false;
        }
    }

    [RelayCommand(CanExecute = nameof(CanPerformTagAction))]
    private async Task SetModeAsync()
    {
        IsBusy = true;
        try
        {
            if (!EncryptionKey.TryCreate(FactoryKeyText, out var factoryKey))
            {
                Log("Invalid factory key.");
                return;
            }

            var channel = ParseChannel();
            var modeValue = (byte)SelectedMode;

            Log($"Preparing to set mode {modeValue} on tag {SelectedTag!.Uid}...");
            await _communicationService.SetSessionParamsAsync(channel, SynctrainLength, 440, 400);
            await _communicationService.WriteGatewayKeyAsync(factoryKey!);

            var data = new byte[] { modeValue };
            Log($"Writing mode {modeValue} to tag {SelectedTag.Uid}...");
            await _communicationService.WriteToTagAsync(SelectedTag.Uid, 0xD1, 1, data);
            Log($"Mode {modeValue} set successfully.");
        }
        catch (Exception ex)
        {
            Log($"Set mode error: {ex.Message}");
        }
        finally
        {
            IsBusy = false;
        }
    }

    private bool CanPerformTagAction() => !IsBusy && IsConnected && SelectedTag is not null;

    [RelayCommand]
    private void SwapKeys()
    {
        (FactoryKeyText, NewKeyText) = (NewKeyText, FactoryKeyText);
        SaveSettings();
    }

    [RelayCommand]
    private void ClearOutput()
    {
        OutputLog.Clear();
    }

    [RelayCommand]
    private void ClearAll()
    {
        OutputLog.Clear();
        FactoryKeyTags.Clear();
        NewKeyTags.Clear();
        SelectedTag = null;
    }

    private static byte[] GetUtcTimeBytes(int addSeconds = 0)
    {
        var epoch = new DateTime(1970, 1, 1, 0, 0, 0, DateTimeKind.Utc);
        var unixTime = (uint)(DateTime.UtcNow.AddSeconds(addSeconds) - epoch).TotalSeconds;
        // Big-endian byte order to match C++ protocol
        var bytes = BitConverter.GetBytes(unixTime);
        if (BitConverter.IsLittleEndian)
            Array.Reverse(bytes);
        return bytes;
    }
}
