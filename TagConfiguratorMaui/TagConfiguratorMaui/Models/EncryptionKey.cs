using System.Text.RegularExpressions;

namespace TagConfiguratorMaui.Models;

public partial class EncryptionKey
{
    private readonly string _hex;

    private EncryptionKey(string hex)
    {
        _hex = hex.ToUpperInvariant();
    }

    public static EncryptionKey Create(string hex)
    {
        if (string.IsNullOrWhiteSpace(hex))
            throw new ArgumentException("Encryption key must not be empty.");

        var cleaned = hex.Trim();
        if (cleaned.Length != 32)
            throw new ArgumentException($"Encryption key must be exactly 32 hex characters, got {cleaned.Length}.");

        if (!HexPattern().IsMatch(cleaned))
            throw new ArgumentException("Encryption key must contain only hexadecimal characters (0-9, A-F).");

        return new EncryptionKey(cleaned);
    }

    public static bool TryCreate(string hex, out EncryptionKey? key)
    {
        try
        {
            key = Create(hex);
            return true;
        }
        catch
        {
            key = null;
            return false;
        }
    }

    public byte[] ToBytes()
    {
        var bytes = new byte[16];
        for (var i = 0; i < 16; i++)
        {
            bytes[i] = Convert.ToByte(_hex.Substring(i * 2, 2), 16);
        }
        return bytes;
    }

    public override string ToString() => _hex;

    public override bool Equals(object? obj) =>
        obj is EncryptionKey other && _hex == other._hex;

    public override int GetHashCode() => _hex.GetHashCode();

    [GeneratedRegex("^[0-9A-Fa-f]{32}$")]
    private static partial Regex HexPattern();
}
