use crate::alp::AlpError;

const CMD_NEW_SESSION: u8 = 0x02;
const CMD_OPEN_REQUEST: u8 = 0x03;
const CMD_CLOSE_REQUEST: u8 = 0x04;
const CMD_START_FLOOD: u8 = 0x05;
const CMD_START_DIALOG: u8 = 0x06;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum Addressing {
    Unicast = 0x00,
    Broadcast = 0x40,
    Anycast = 0x80,
    Multicast = 0xC0,
}

impl TryFrom<u8> for Addressing {
    type Error = u8;
    fn try_from(v: u8) -> Result<Self, u8> {
        match v {
            0x00 => Ok(Self::Unicast),
            0x40 => Ok(Self::Broadcast),
            0x80 => Ok(Self::Anycast),
            0xC0 => Ok(Self::Multicast),
            other => Err(other),
        }
    }
}

#[derive(Debug, Clone, PartialEq)]
pub struct SessionData {
    pub channel: u8,
    pub subnet: u8,
    pub subnet_mask: u8,
    pub frame_control_flags: u8,
    pub frame_control_flag_mask: u8,
    pub timeout: u16,
    pub dlls_header: Vec<u8>,
}

#[derive(Debug, Clone, PartialEq)]
pub enum OpenRequestData {
    UnicastVid(u16),
    UnicastUid(u64),
    Broadcast,
    Anycast {
        hop_code: u8,
        hop_ext: u8,
        origin_id: Vec<u8>,
        dest_id: Vec<u8>,
    },
    Multicast,
}

#[derive(Debug, Clone, PartialEq)]
pub enum SystemMessage {
    NewSession(SessionData),
    OpenRequest(OpenRequestData),
    CloseRequest,
    StartDialog,
    StartFlood { duration: u16 },
    Response { ret_val: u16 },
}

impl SystemMessage {
    pub fn parse(cmd: u8, payload: &[u8]) -> Result<Self, AlpError> {
        match cmd {
            CMD_NEW_SESSION => {
                if payload.len() < 7 {
                    return Err(AlpError::PayloadTooShort { needed: 7, got: payload.len() });
                }
                Ok(Self::NewSession(SessionData {
                    channel: payload[0],
                    subnet: payload[1],
                    subnet_mask: payload[2],
                    frame_control_flags: payload[3],
                    frame_control_flag_mask: payload[4],
                    timeout: u16::from_be_bytes([payload[5], payload[6]]),
                    dlls_header: payload[7..].to_vec(),
                }))
            }
            CMD_OPEN_REQUEST => {
                if payload.is_empty() {
                    return Err(AlpError::PayloadTooShort { needed: 1, got: 0 });
                }
                let addressing = Addressing::try_from(payload[0])
                    .map_err(|v| AlpError::InvalidData(format!("unknown addressing: {v:#04x}")))?;
                match addressing {
                    Addressing::Unicast => {
                        if payload.len() < 2 {
                            return Err(AlpError::PayloadTooShort { needed: 2, got: payload.len() });
                        }
                        let id_len = payload[1] as usize;
                        if payload.len() < 2 + id_len {
                            return Err(AlpError::PayloadTooShort { needed: 2 + id_len, got: payload.len() });
                        }
                        match id_len {
                            2 => {
                                let vid = u16::from_be_bytes([payload[2], payload[3]]);
                                Ok(Self::OpenRequest(OpenRequestData::UnicastVid(vid)))
                            }
                            8 => {
                                let uid = u64::from_be_bytes(payload[2..10].try_into().unwrap());
                                Ok(Self::OpenRequest(OpenRequestData::UnicastUid(uid)))
                            }
                            _ => Err(AlpError::InvalidData(format!("invalid unicast ID length: {id_len}")))
                        }
                    }
                    Addressing::Broadcast => Ok(Self::OpenRequest(OpenRequestData::Broadcast)),
                    Addressing::Anycast => {
                        if payload.len() < 4 {
                            return Err(AlpError::PayloadTooShort { needed: 4, got: payload.len() });
                        }
                        let hop_code = payload[1];
                        let hop_ext = payload[2];
                        let origin_len = payload[3] as usize;
                        if payload.len() < 4 + origin_len + 1 {
                            return Err(AlpError::PayloadTooShort { needed: 4 + origin_len + 1, got: payload.len() });
                        }
                        let origin_id = payload[4..4 + origin_len].to_vec();
                        let dest_len = payload[4 + origin_len] as usize;
                        if payload.len() < 4 + origin_len + 1 + dest_len {
                            return Err(AlpError::PayloadTooShort { needed: 4 + origin_len + 1 + dest_len, got: payload.len() });
                        }
                        let dest_id = payload[5 + origin_len..5 + origin_len + dest_len].to_vec();
                        Ok(Self::OpenRequest(OpenRequestData::Anycast {
                            hop_code, hop_ext, origin_id, dest_id,
                        }))
                    }
                    Addressing::Multicast => Ok(Self::OpenRequest(OpenRequestData::Multicast)),
                }
            }
            CMD_CLOSE_REQUEST => Ok(Self::CloseRequest),
            CMD_START_DIALOG => Ok(Self::StartDialog),
            CMD_START_FLOOD => {
                if payload.len() < 2 {
                    return Err(AlpError::PayloadTooShort { needed: 2, got: payload.len() });
                }
                Ok(Self::StartFlood {
                    duration: u16::from_be_bytes([payload[0], payload[1]]),
                })
            }
            // Response messages use the same directive but come from tags
            _ => {
                // Try parsing as system response (retval u16 BE)
                if payload.len() >= 2 {
                    Ok(Self::Response {
                        ret_val: u16::from_be_bytes([payload[0], payload[1]]),
                    })
                } else {
                    Err(AlpError::UnknownCommand(cmd))
                }
            }
        }
    }

    pub fn to_parts(&self) -> (u8, Vec<u8>) {
        match self {
            Self::NewSession(s) => {
                let mut buf = Vec::with_capacity(7 + s.dlls_header.len());
                buf.push(s.channel);
                buf.push(s.subnet);
                buf.push(s.subnet_mask);
                buf.push(s.frame_control_flags);
                buf.push(s.frame_control_flag_mask);
                buf.extend_from_slice(&s.timeout.to_be_bytes());
                buf.extend_from_slice(&s.dlls_header);
                (CMD_NEW_SESSION, buf)
            }
            Self::OpenRequest(data) => {
                let mut buf = Vec::new();
                match data {
                    OpenRequestData::UnicastVid(vid) => {
                        buf.push(Addressing::Unicast as u8);
                        buf.push(2);
                        buf.extend_from_slice(&vid.to_be_bytes());
                    }
                    OpenRequestData::UnicastUid(uid) => {
                        buf.push(Addressing::Unicast as u8);
                        buf.push(8);
                        buf.extend_from_slice(&uid.to_be_bytes());
                    }
                    OpenRequestData::Broadcast => {
                        buf.push(Addressing::Broadcast as u8);
                    }
                    OpenRequestData::Anycast { hop_code, hop_ext, origin_id, dest_id } => {
                        buf.push(Addressing::Anycast as u8);
                        buf.push(*hop_code);
                        buf.push(*hop_ext);
                        buf.push(origin_id.len() as u8);
                        buf.extend_from_slice(origin_id);
                        buf.push(dest_id.len() as u8);
                        buf.extend_from_slice(dest_id);
                    }
                    OpenRequestData::Multicast => {
                        buf.push(Addressing::Multicast as u8);
                    }
                }
                (CMD_OPEN_REQUEST, buf)
            }
            Self::CloseRequest => (CMD_CLOSE_REQUEST, vec![]),
            Self::StartDialog => (CMD_START_DIALOG, vec![]),
            Self::StartFlood { duration } => {
                (CMD_START_FLOOD, duration.to_be_bytes().to_vec())
            }
            Self::Response { ret_val } => {
                // Use a distinct cmd value for response — in practice this is parsed
                // from incoming frames where the cmd varies
                (0x00, ret_val.to_be_bytes().to_vec())
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn new_session_roundtrip() {
        let msg = SystemMessage::NewSession(SessionData {
            channel: 0x07, subnet: 0x01, subnet_mask: 0xFF,
            frame_control_flags: 0x00, frame_control_flag_mask: 0x00,
            timeout: 1000, dlls_header: vec![0xAA, 0xBB],
        });
        let (cmd, payload) = msg.to_parts();
        let parsed = SystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn open_request_unicast_vid_roundtrip() {
        let msg = SystemMessage::OpenRequest(OpenRequestData::UnicastVid(0x1234));
        let (cmd, payload) = msg.to_parts();
        let parsed = SystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn open_request_unicast_uid_roundtrip() {
        let msg = SystemMessage::OpenRequest(OpenRequestData::UnicastUid(0x0102030405060708));
        let (cmd, payload) = msg.to_parts();
        let parsed = SystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn open_request_broadcast_roundtrip() {
        let msg = SystemMessage::OpenRequest(OpenRequestData::Broadcast);
        let (cmd, payload) = msg.to_parts();
        let parsed = SystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn open_request_anycast_roundtrip() {
        let msg = SystemMessage::OpenRequest(OpenRequestData::Anycast {
            hop_code: 3, hop_ext: 0, origin_id: vec![0x01, 0x02], dest_id: vec![0x03, 0x04],
        });
        let (cmd, payload) = msg.to_parts();
        let parsed = SystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn close_request_roundtrip() {
        let msg = SystemMessage::CloseRequest;
        let (cmd, payload) = msg.to_parts();
        let parsed = SystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn start_flood_roundtrip() {
        let msg = SystemMessage::StartFlood { duration: 5000 };
        let (cmd, payload) = msg.to_parts();
        let parsed = SystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn start_dialog_roundtrip() {
        let msg = SystemMessage::StartDialog;
        let (cmd, payload) = msg.to_parts();
        let parsed = SystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }
}
