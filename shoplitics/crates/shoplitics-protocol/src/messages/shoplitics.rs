use crate::alp::AlpError;

const CMD_SEND_DATA: u8 = 0x01;
const CMD_TX_DONE: u8 = 0x02;
const CMD_LOG_ISF: u8 = 0x03;
const CMD_ATT_REQUEST: u8 = 0x04;
const CMD_SHELL_DATA_TO_SRAM: u8 = 0x05;
const CMD_SETTING_INIT: u8 = 0x06;

#[derive(Debug, Clone, PartialEq)]
pub struct TxDone {
    pub command_type: u8,
    pub opcode: u8,
    pub command_data: u8,
}

#[derive(Debug, Clone, PartialEq)]
pub struct LogIsf {
    pub isf_id: u8,
    pub offset: u8,
    pub file_data: Vec<u8>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct ShellDataToSramSlot {
    pub slot: u8,
    pub source_port: u8,
    pub dest_port: u8,
    pub data: Vec<u8>,
}

#[derive(Debug, Clone, PartialEq)]
pub enum ShopliticsMessage {
    SendData { payload: Vec<u8> },
    TxDone(TxDone),
    LogIsf(LogIsf),
    AttRequest { time_to_att: u16 },
    ShellDataToSram(ShellDataToSramSlot),
    SettingInit { payload: Vec<u8> },
}

impl ShopliticsMessage {
    pub fn parse(cmd: u8, payload: &[u8]) -> Result<Self, AlpError> {
        match cmd {
            CMD_SEND_DATA => {
                Ok(Self::SendData { payload: payload.to_vec() })
            }
            CMD_TX_DONE => {
                if payload.len() < 2 {
                    return Err(AlpError::PayloadTooShort { needed: 2, got: payload.len() });
                }
                Ok(Self::TxDone(TxDone {
                    command_type: payload[0] & 0x70,
                    opcode: payload[0] & 0x0F,
                    command_data: payload[1],
                }))
            }
            CMD_LOG_ISF => {
                if payload.len() < 2 {
                    return Err(AlpError::PayloadTooShort { needed: 2, got: payload.len() });
                }
                Ok(Self::LogIsf(LogIsf {
                    isf_id: payload[0],
                    offset: payload[1],
                    file_data: payload[2..].to_vec(),
                }))
            }
            CMD_ATT_REQUEST => {
                if payload.len() < 2 {
                    return Err(AlpError::PayloadTooShort { needed: 2, got: payload.len() });
                }
                Ok(Self::AttRequest {
                    time_to_att: u16::from_be_bytes([payload[0], payload[1]]),
                })
            }
            CMD_SHELL_DATA_TO_SRAM => {
                if payload.len() < 4 {
                    return Err(AlpError::PayloadTooShort { needed: 4, got: payload.len() });
                }
                let slot = payload[0];
                let data_len = payload[1] as usize;
                let source_port = payload[2];
                let dest_port = payload[3];
                let data = if payload.len() >= 4 + data_len {
                    payload[4..4 + data_len].to_vec()
                } else {
                    payload[4..].to_vec()
                };
                Ok(Self::ShellDataToSram(ShellDataToSramSlot {
                    slot, source_port, dest_port, data,
                }))
            }
            CMD_SETTING_INIT => {
                Ok(Self::SettingInit { payload: payload.to_vec() })
            }
            other => Err(AlpError::UnknownCommand(other)),
        }
    }

    pub fn to_parts(&self) -> (u8, Vec<u8>) {
        match self {
            Self::SendData { payload } => (CMD_SEND_DATA, payload.clone()),
            Self::TxDone(tx) => {
                let combined = (tx.command_type & 0x70) | (tx.opcode & 0x0F);
                (CMD_TX_DONE, vec![combined, tx.command_data])
            }
            Self::LogIsf(log) => {
                let mut buf = Vec::with_capacity(2 + log.file_data.len());
                buf.push(log.isf_id);
                buf.push(log.offset);
                buf.extend_from_slice(&log.file_data);
                (CMD_LOG_ISF, buf)
            }
            Self::AttRequest { time_to_att } => {
                (CMD_ATT_REQUEST, time_to_att.to_be_bytes().to_vec())
            }
            Self::ShellDataToSram(s) => {
                let mut buf = Vec::with_capacity(4 + s.data.len());
                buf.push(s.slot);
                buf.push(s.data.len() as u8);
                buf.push(s.source_port);
                buf.push(s.dest_port);
                buf.extend_from_slice(&s.data);
                (CMD_SHELL_DATA_TO_SRAM, buf)
            }
            Self::SettingInit { payload } => (CMD_SETTING_INIT, payload.clone()),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn tx_done_roundtrip() {
        let msg = ShopliticsMessage::TxDone(TxDone {
            command_type: 0x40,
            opcode: 0x0F,
            command_data: 0x01,
        });
        let (cmd, payload) = msg.to_parts();
        let parsed = ShopliticsMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn log_isf_roundtrip() {
        let msg = ShopliticsMessage::LogIsf(LogIsf {
            isf_id: 0x01, offset: 0x00, file_data: vec![0xAA, 0xBB, 0xCC],
        });
        let (cmd, payload) = msg.to_parts();
        let parsed = ShopliticsMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn att_request_roundtrip() {
        let msg = ShopliticsMessage::AttRequest { time_to_att: 5000 };
        let (cmd, payload) = msg.to_parts();
        let parsed = ShopliticsMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn shell_data_to_sram_roundtrip() {
        let msg = ShopliticsMessage::ShellDataToSram(ShellDataToSramSlot {
            slot: 0x02, source_port: 0x10, dest_port: 0x11, data: vec![0xDE, 0xAD],
        });
        let (cmd, payload) = msg.to_parts();
        let parsed = ShopliticsMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn send_data_roundtrip() {
        let msg = ShopliticsMessage::SendData { payload: vec![0x01, 0x02, 0x03] };
        let (cmd, payload) = msg.to_parts();
        let parsed = ShopliticsMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }
}
