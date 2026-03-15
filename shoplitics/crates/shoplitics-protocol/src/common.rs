#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum ErrorCode {
    Timeout = 0,
    Disconnected = 1,
    MessageParseError = 2,
    RadioError = 3,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum Compression {
    None = 0,
    Ccitt3 = 1,
    Lz77 = 2,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum ShellCommandPort {
    ShowLayout = 0x10,
    UploadData = 0x11,
    DeleteData = 0x12,
    ShowImage = 0x13,
    ShowText = 0x14,
    EraseFlash = 0x15,
    EndPacket = 0x16,
    ShowScreen = 0x17,
    ResetBeacon = 0x1B,
    NetworkSyncMessage = 0x40,
    UploadDataResponse = 0x41,
    Error = 0x50,
    ErrorPacketMissing = 0x51,
    StoreMirror = 0x61,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum ContentType {
    ImagePlaceholder = 0x01,
    TextPlaceholder = 0x02,
    Layout = 0x03,
    Compression = 0x10,
    Font = 0x20,
    Text = 0x30,
    Image = 0x40,
    Screen = 0x50,
    FirmwareGecko = 0x60,
    FirmwareCc430 = 0x70,
    RtlsRule = 0x80,
    AreaRule = 0x90,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum EventType {
    Normal = 0,
    Error = 1,
    Security = 2,
}

impl TryFrom<u8> for EventType {
    type Error = u8;
    fn try_from(v: u8) -> Result<Self, u8> {
        match v {
            0 => Ok(Self::Normal),
            1 => Ok(Self::Error),
            2 => Ok(Self::Security),
            other => Err(other),
        }
    }
}

impl TryFrom<u8> for ShellCommandPort {
    type Error = u8;
    fn try_from(v: u8) -> Result<Self, u8> {
        match v {
            0x10 => Ok(Self::ShowLayout),
            0x11 => Ok(Self::UploadData),
            0x12 => Ok(Self::DeleteData),
            0x13 => Ok(Self::ShowImage),
            0x14 => Ok(Self::ShowText),
            0x15 => Ok(Self::EraseFlash),
            0x16 => Ok(Self::EndPacket),
            0x17 => Ok(Self::ShowScreen),
            0x1B => Ok(Self::ResetBeacon),
            0x40 => Ok(Self::NetworkSyncMessage),
            0x41 => Ok(Self::UploadDataResponse),
            0x50 => Ok(Self::Error),
            0x51 => Ok(Self::ErrorPacketMissing),
            0x61 => Ok(Self::StoreMirror),
            other => Err(other),
        }
    }
}

impl TryFrom<u8> for ContentType {
    type Error = u8;
    fn try_from(v: u8) -> Result<Self, u8> {
        match v {
            0x01 => Ok(Self::ImagePlaceholder),
            0x02 => Ok(Self::TextPlaceholder),
            0x03 => Ok(Self::Layout),
            0x10 => Ok(Self::Compression),
            0x20 => Ok(Self::Font),
            0x30 => Ok(Self::Text),
            0x40 => Ok(Self::Image),
            0x50 => Ok(Self::Screen),
            0x60 => Ok(Self::FirmwareGecko),
            0x70 => Ok(Self::FirmwareCc430),
            0x80 => Ok(Self::RtlsRule),
            0x90 => Ok(Self::AreaRule),
            other => Err(other),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn event_type_roundtrip() {
        assert_eq!(EventType::try_from(0u8), Ok(EventType::Normal));
        assert_eq!(EventType::try_from(1u8), Ok(EventType::Error));
        assert_eq!(EventType::try_from(2u8), Ok(EventType::Security));
        assert_eq!(EventType::try_from(3u8), Err(3));
    }

    #[test]
    fn shell_command_port_roundtrip() {
        assert_eq!(ShellCommandPort::try_from(0x10u8), Ok(ShellCommandPort::ShowLayout));
        assert_eq!(ShellCommandPort::try_from(0x61u8), Ok(ShellCommandPort::StoreMirror));
        assert_eq!(ShellCommandPort::try_from(0xFFu8), Err(0xFF));
    }

    #[test]
    fn content_type_roundtrip() {
        assert_eq!(ContentType::try_from(0x40u8), Ok(ContentType::Image));
        assert_eq!(ContentType::try_from(0x99u8), Err(0x99));
    }
}
