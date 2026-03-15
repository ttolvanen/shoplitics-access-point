use crate::alp::AlpError;

const CMD_ISF_QUERY: u8 = 0x01;
const CMD_DATASTREAM: u8 = 0x02;
const CMD_INVENTORY: u8 = 0x05;
const CMD_SHELL_COMMAND: u8 = 0x06;
const CMD_ANNOUNCEMENT_OF_FILE: u8 = 0x07;

#[derive(Debug, Clone, PartialEq)]
pub struct ResponseHeader {
    pub vid_used: bool,
    pub sender_id: Vec<u8>,
    pub rssi: i8,
}

impl ResponseHeader {
    fn parse(payload: &[u8]) -> Result<(Self, usize), AlpError> {
        if payload.is_empty() {
            return Err(AlpError::PayloadTooShort { needed: 1, got: 0 });
        }
        let vid_used = payload[0] & 0x01 != 0;
        let (id_len, rssi_offset) = if vid_used { (2, 3) } else { (8, 9) };
        if payload.len() < rssi_offset + 1 {
            return Err(AlpError::PayloadTooShort { needed: rssi_offset + 1, got: payload.len() });
        }
        let sender_id = payload[1..1 + id_len].to_vec();
        let rssi = payload[rssi_offset] as i8;
        let data_start = rssi_offset + 1;
        Ok((Self { vid_used, sender_id, rssi }, data_start))
    }

    fn to_bytes(&self) -> Vec<u8> {
        let mut buf = Vec::new();
        let flags = if self.vid_used { 0x01u8 } else { 0x00 };
        buf.push(flags);
        buf.extend_from_slice(&self.sender_id);
        buf.push(self.rssi as u8);
        buf
    }
}

#[derive(Debug, Clone, PartialEq)]
pub enum ResponseMessage {
    IsfQuery {
        header: ResponseHeader,
        file_id: u8,
        offset: u8,
        data: Vec<u8>,
    },
    Datastream {
        header: ResponseHeader,
        alp_payload: Vec<u8>,
    },
    Inventory {
        header: ResponseHeader,
    },
    ShellCommand {
        header: ResponseHeader,
        source_port: u8,
        dest_port: u8,
        data: Vec<u8>,
    },
    AnnouncementOfFile {
        header: ResponseHeader,
        file_id: u8,
        offset: u8,
        data: Vec<u8>,
    },
}

impl ResponseMessage {
    pub fn parse(cmd: u8, payload: &[u8]) -> Result<Self, AlpError> {
        let (header, data_start) = ResponseHeader::parse(payload)?;

        match cmd {
            CMD_ISF_QUERY | CMD_ANNOUNCEMENT_OF_FILE => {
                if payload.len() < data_start + 3 {
                    return Err(AlpError::PayloadTooShort { needed: data_start + 3, got: payload.len() });
                }
                let file_id = payload[data_start];
                let offset = payload[data_start + 1];
                let length = payload[data_start + 2] as usize;
                let data = if payload.len() >= data_start + 3 + length {
                    payload[data_start + 3..data_start + 3 + length].to_vec()
                } else {
                    payload[data_start + 3..].to_vec()
                };
                if cmd == CMD_ANNOUNCEMENT_OF_FILE {
                    Ok(Self::AnnouncementOfFile { header, file_id, offset, data })
                } else {
                    Ok(Self::IsfQuery { header, file_id, offset, data })
                }
            }
            CMD_DATASTREAM => {
                let alp_payload = payload[data_start..].to_vec();
                Ok(Self::Datastream { header, alp_payload })
            }
            CMD_INVENTORY => {
                Ok(Self::Inventory { header })
            }
            CMD_SHELL_COMMAND => {
                if payload.len() < data_start + 2 {
                    return Err(AlpError::PayloadTooShort { needed: data_start + 2, got: payload.len() });
                }
                let source_port = payload[data_start];
                let dest_port = payload[data_start + 1];
                let data = payload[data_start + 2..].to_vec();
                Ok(Self::ShellCommand { header, source_port, dest_port, data })
            }
            other => Err(AlpError::UnknownCommand(other)),
        }
    }

    pub fn to_parts(&self) -> (u8, Vec<u8>) {
        match self {
            Self::IsfQuery { header, file_id, offset, data } => {
                let mut buf = header.to_bytes();
                buf.push(*file_id);
                buf.push(*offset);
                buf.push(data.len() as u8);
                buf.extend_from_slice(data);
                (CMD_ISF_QUERY, buf)
            }
            Self::Datastream { header, alp_payload } => {
                let mut buf = header.to_bytes();
                buf.extend_from_slice(alp_payload);
                (CMD_DATASTREAM, buf)
            }
            Self::Inventory { header } => {
                (CMD_INVENTORY, header.to_bytes())
            }
            Self::ShellCommand { header, source_port, dest_port, data } => {
                let mut buf = header.to_bytes();
                buf.push(*source_port);
                buf.push(*dest_port);
                buf.extend_from_slice(data);
                (CMD_SHELL_COMMAND, buf)
            }
            Self::AnnouncementOfFile { header, file_id, offset, data } => {
                let mut buf = header.to_bytes();
                buf.push(*file_id);
                buf.push(*offset);
                buf.push(data.len() as u8);
                buf.extend_from_slice(data);
                (CMD_ANNOUNCEMENT_OF_FILE, buf)
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn make_vid_header() -> ResponseHeader {
        ResponseHeader { vid_used: true, sender_id: vec![0x12, 0x34], rssi: -50 }
    }

    fn make_uid_header() -> ResponseHeader {
        ResponseHeader {
            vid_used: false,
            sender_id: vec![0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08],
            rssi: -70,
        }
    }

    #[test]
    fn isf_query_vid_roundtrip() {
        let msg = ResponseMessage::IsfQuery {
            header: make_vid_header(),
            file_id: 0x01, offset: 0x00, data: vec![0xAA, 0xBB],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = ResponseMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn isf_query_uid_roundtrip() {
        let msg = ResponseMessage::IsfQuery {
            header: make_uid_header(),
            file_id: 0x02, offset: 0x10, data: vec![0xCC],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = ResponseMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn shell_command_roundtrip() {
        let msg = ResponseMessage::ShellCommand {
            header: make_vid_header(),
            source_port: 0x10, dest_port: 0x11, data: vec![0x01, 0x02, 0x03],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = ResponseMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn datastream_roundtrip() {
        let msg = ResponseMessage::Datastream {
            header: make_vid_header(),
            alp_payload: vec![0xDD, 0x00, 0x02, 0x02, 0x01, 0x01, 0xAA, 0xBB],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = ResponseMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn inventory_roundtrip() {
        let msg = ResponseMessage::Inventory { header: make_uid_header() };
        let (cmd, payload) = msg.to_parts();
        let parsed = ResponseMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn announcement_of_file_roundtrip() {
        let msg = ResponseMessage::AnnouncementOfFile {
            header: make_vid_header(),
            file_id: 0x03, offset: 0x00, data: vec![0x01],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = ResponseMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }
}
