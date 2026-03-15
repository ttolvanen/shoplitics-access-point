use crate::alp::AlpError;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AckMessage {
    Ack,
    Nack,
}

impl AckMessage {
    pub fn parse(cmd: u8) -> Result<Self, AlpError> {
        match cmd {
            0x00 => Ok(Self::Ack),
            0x7F => Ok(Self::Nack),
            other => Err(AlpError::UnknownCommand(other)),
        }
    }

    pub fn command(&self) -> u8 {
        match self {
            Self::Ack => 0x00,
            Self::Nack => 0x7F,
        }
    }

    pub fn is_ack(&self) -> bool {
        matches!(self, Self::Ack)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn ack_parse_and_command() {
        assert_eq!(AckMessage::parse(0x00).unwrap(), AckMessage::Ack);
        assert_eq!(AckMessage::parse(0x7F).unwrap(), AckMessage::Nack);
        assert!(AckMessage::parse(0x01).is_err());
        assert_eq!(AckMessage::Ack.command(), 0x00);
        assert_eq!(AckMessage::Nack.command(), 0x7F);
    }
}
