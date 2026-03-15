use crate::messages;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum DirectiveId {
    Null = 0x00,
    FileSystem = 0x01,
    Sensor = 0x02,
    DashForth = 0x03,
    Logger = 0x04,
    Security1 = 0x10,
    Security2 = 0x11,
    Security3 = 0x12,
    Security4 = 0x13,
    Session = 0x80,
    System = 0x81,
    Query = 0x82,
    Response = 0x83,
    Shoplitics = 0x84,
}

impl TryFrom<u8> for DirectiveId {
    type Error = u8;
    fn try_from(v: u8) -> Result<Self, u8> {
        match v {
            0x00 => Ok(Self::Null),
            0x01 => Ok(Self::FileSystem),
            0x02 => Ok(Self::Sensor),
            0x03 => Ok(Self::DashForth),
            0x04 => Ok(Self::Logger),
            0x10 => Ok(Self::Security1),
            0x11 => Ok(Self::Security2),
            0x12 => Ok(Self::Security3),
            0x13 => Ok(Self::Security4),
            0x80 => Ok(Self::Session),
            0x81 => Ok(Self::System),
            0x82 => Ok(Self::Query),
            0x83 => Ok(Self::Response),
            0x84 => Ok(Self::Shoplitics),
            other => Err(other),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum TypeNameFormat {
    Unknown = 0x05,
    Unchanged = 0x06,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum FileBlock {
    Gfb = 0x10,
    Isfsb = 0x20,
    Isfb = 0x30,
}

impl TryFrom<u8> for FileBlock {
    type Error = u8;
    fn try_from(v: u8) -> Result<Self, u8> {
        match v {
            0x10 => Ok(Self::Gfb),
            0x20 => Ok(Self::Isfsb),
            0x30 => Ok(Self::Isfb),
            other => Err(other),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum FileError {
    NoError = 0x00,
    IdDoesntExist = 0x01,
    IdAlreadyExists = 0x02,
    FileUnrestoreable = 0x03,
    NoPermission = 0x04,
    LengthBeyondLimit = 0x05,
    AllocBeyondLimit = 0x06,
    OffsetOutOfBounds = 0x07,
    DataOutOfBounds = 0x08,
    Unknown = 0xFF,
}

impl TryFrom<u8> for FileError {
    type Error = u8;
    fn try_from(v: u8) -> Result<Self, u8> {
        match v {
            0x00 => Ok(Self::NoError),
            0x01 => Ok(Self::IdDoesntExist),
            0x02 => Ok(Self::IdAlreadyExists),
            0x03 => Ok(Self::FileUnrestoreable),
            0x04 => Ok(Self::NoPermission),
            0x05 => Ok(Self::LengthBeyondLimit),
            0x06 => Ok(Self::AllocBeyondLimit),
            0x07 => Ok(Self::OffsetOutOfBounds),
            0x08 => Ok(Self::DataOutOfBounds),
            0xFF => Ok(Self::Unknown),
            other => Err(other),
        }
    }
}

/// Error type for ALP message parsing.
#[derive(Debug, thiserror::Error)]
pub enum AlpError {
    #[error("payload too short: need {needed} bytes, got {got}")]
    PayloadTooShort { needed: usize, got: usize },
    #[error("unknown directive ID: {0:#04x}")]
    UnknownDirectiveId(u8),
    #[error("unknown command: {0:#04x}")]
    UnknownCommand(u8),
    #[error("invalid data: {0}")]
    InvalidData(String),
}

/// Parsed ALP message dispatched by directive ID.
#[derive(Debug, Clone, PartialEq)]
pub enum AlpMessage {
    Ack(messages::ack::AckMessage),
    FileSystem(messages::filesystem::FileSystemMessage),
    System(messages::system::SystemMessage),
    Query(messages::query::QueryMessage),
    Response(messages::response::ResponseMessage),
    Shoplitics(messages::shoplitics::ShopliticsMessage),
    Logger(messages::logger::LoggerMessage),
}

impl AlpMessage {
    /// Parse an ALP message from directive_id, directive_cmd (lower 7 bits), and payload bytes.
    pub fn parse(directive_id: u8, directive_cmd: u8, payload: &[u8]) -> Result<Self, AlpError> {
        let dir_id = DirectiveId::try_from(directive_id)
            .map_err(AlpError::UnknownDirectiveId)?;
        let cmd = directive_cmd & 0x7F;

        match dir_id {
            DirectiveId::Null => {
                Ok(AlpMessage::Ack(messages::ack::AckMessage::parse(cmd)?))
            }
            DirectiveId::FileSystem => {
                Ok(AlpMessage::FileSystem(messages::filesystem::FileSystemMessage::parse(cmd, payload)?))
            }
            DirectiveId::System => {
                Ok(AlpMessage::System(messages::system::SystemMessage::parse(cmd, payload)?))
            }
            DirectiveId::Query => {
                Ok(AlpMessage::Query(messages::query::QueryMessage::parse(cmd, payload)?))
            }
            DirectiveId::Response => {
                Ok(AlpMessage::Response(messages::response::ResponseMessage::parse(cmd, payload)?))
            }
            DirectiveId::Shoplitics => {
                Ok(AlpMessage::Shoplitics(messages::shoplitics::ShopliticsMessage::parse(cmd, payload)?))
            }
            DirectiveId::Logger => {
                Ok(AlpMessage::Logger(messages::logger::LoggerMessage::parse(cmd, payload)?))
            }
            _ => Err(AlpError::UnknownCommand(directive_id)),
        }
    }

    /// Serialize the message back to (directive_id, directive_cmd, payload).
    pub fn to_parts(&self) -> (u8, u8, Vec<u8>) {
        match self {
            AlpMessage::Ack(m) => (DirectiveId::Null as u8, m.command(), vec![]),
            AlpMessage::FileSystem(m) => {
                let (cmd, payload) = m.to_parts();
                (DirectiveId::FileSystem as u8, cmd, payload)
            }
            AlpMessage::System(m) => {
                let (cmd, payload) = m.to_parts();
                (DirectiveId::System as u8, cmd, payload)
            }
            AlpMessage::Query(m) => {
                let (cmd, payload) = m.to_parts();
                (DirectiveId::Query as u8, cmd, payload)
            }
            AlpMessage::Response(m) => {
                let (cmd, payload) = m.to_parts();
                (DirectiveId::Response as u8, cmd, payload)
            }
            AlpMessage::Shoplitics(m) => {
                let (cmd, payload) = m.to_parts();
                (DirectiveId::Shoplitics as u8, cmd, payload)
            }
            AlpMessage::Logger(m) => {
                let (cmd, payload) = m.to_parts();
                (DirectiveId::Logger as u8, cmd, payload)
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn directive_id_roundtrip() {
        assert_eq!(DirectiveId::try_from(0x84u8), Ok(DirectiveId::Shoplitics));
        assert_eq!(DirectiveId::try_from(0xFFu8), Err(0xFF));
    }

    #[test]
    fn file_block_roundtrip() {
        assert_eq!(FileBlock::try_from(0x30u8), Ok(FileBlock::Isfb));
        assert_eq!(FileBlock::try_from(0x00u8), Err(0x00));
    }

    #[test]
    fn file_error_roundtrip() {
        assert_eq!(FileError::try_from(0x04u8), Ok(FileError::NoPermission));
        assert_eq!(FileError::try_from(0xFEu8), Err(0xFE));
    }

    #[test]
    fn parse_ack() {
        let msg = AlpMessage::parse(0x00, 0x00, &[]).unwrap();
        assert!(matches!(msg, AlpMessage::Ack(messages::ack::AckMessage::Ack)));
    }

    #[test]
    fn parse_nack() {
        let msg = AlpMessage::parse(0x00, 0x7F, &[]).unwrap();
        assert!(matches!(msg, AlpMessage::Ack(messages::ack::AckMessage::Nack)));
    }

    #[test]
    fn ack_roundtrip_via_parts() {
        let msg = AlpMessage::Ack(messages::ack::AckMessage::Ack);
        let (dir_id, cmd, payload) = msg.to_parts();
        let parsed = AlpMessage::parse(dir_id, cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }
}
