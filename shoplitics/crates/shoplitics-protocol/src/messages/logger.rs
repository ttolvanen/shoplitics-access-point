use crate::alp::AlpError;

const CMD_AP_EVENT: u8 = 0x04;
const CMD_TAG_EVENT: u8 = 0x05;

#[derive(Debug, Clone, PartialEq)]
pub struct ApEvent {
    pub event_type: u8,
    pub event_code: u32,
    pub message: Vec<u8>,
}

#[derive(Debug, Clone, PartialEq)]
pub enum LoggerMessage {
    ApEvent(ApEvent),
    TagEvent {
        event: ApEvent,
        tag_id: Vec<u8>,
    },
}

impl LoggerMessage {
    pub fn parse(cmd: u8, payload: &[u8]) -> Result<Self, AlpError> {
        match cmd {
            CMD_AP_EVENT => {
                let event = parse_ap_event(payload)?;
                Ok(Self::ApEvent(event))
            }
            CMD_TAG_EVENT => {
                // TagEvent extends APEvent with tag_id appended
                let event = parse_ap_event(payload)?;
                let msg_len = if payload.len() >= 6 { payload[5] as usize } else { 0 };
                let tag_start = 6 + msg_len;
                let tag_id = if payload.len() > tag_start {
                    payload[tag_start..].to_vec()
                } else {
                    vec![]
                };
                Ok(Self::TagEvent { event, tag_id })
            }
            other => Err(AlpError::UnknownCommand(other)),
        }
    }

    pub fn to_parts(&self) -> (u8, Vec<u8>) {
        match self {
            Self::ApEvent(event) => {
                (CMD_AP_EVENT, serialize_ap_event(event))
            }
            Self::TagEvent { event, tag_id } => {
                let mut buf = serialize_ap_event(event);
                buf.extend_from_slice(tag_id);
                (CMD_TAG_EVENT, buf)
            }
        }
    }
}

fn parse_ap_event(payload: &[u8]) -> Result<ApEvent, AlpError> {
    if payload.len() < 6 {
        return Err(AlpError::PayloadTooShort { needed: 6, got: payload.len() });
    }
    let event_type = payload[0];
    let event_code = u32::from_be_bytes([payload[1], payload[2], payload[3], payload[4]]);
    let msg_len = payload[5] as usize;
    let message = if payload.len() >= 6 + msg_len {
        payload[6..6 + msg_len].to_vec()
    } else {
        payload[6..].to_vec()
    };
    Ok(ApEvent { event_type, event_code, message })
}

fn serialize_ap_event(event: &ApEvent) -> Vec<u8> {
    let mut buf = Vec::with_capacity(6 + event.message.len());
    buf.push(event.event_type);
    buf.extend_from_slice(&event.event_code.to_be_bytes());
    buf.push(event.message.len() as u8);
    buf.extend_from_slice(&event.message);
    buf
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn ap_event_roundtrip() {
        let msg = LoggerMessage::ApEvent(ApEvent {
            event_type: 0x01,
            event_code: 0x00001234,
            message: b"test error".to_vec(),
        });
        let (cmd, payload) = msg.to_parts();
        let parsed = LoggerMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn tag_event_roundtrip() {
        let msg = LoggerMessage::TagEvent {
            event: ApEvent {
                event_type: 0x00,
                event_code: 0xDEADBEEF,
                message: b"hello".to_vec(),
            },
            tag_id: vec![0x01, 0x02, 0x03, 0x04],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = LoggerMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn ap_event_empty_message() {
        let msg = LoggerMessage::ApEvent(ApEvent {
            event_type: 0x02,
            event_code: 0x00000001,
            message: vec![],
        });
        let (cmd, payload) = msg.to_parts();
        let parsed = LoggerMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }
}
