use crate::alp::AlpError;

const CMD_PUT_CMD: u8 = 0x01;
const CMD_PUT_DIALOG: u8 = 0x02;
const CMD_PUT_QUERY: u8 = 0x03;
const CMD_PUT_ACK: u8 = 0x04;
const CMD_PUT_ERROR: u8 = 0x05;
const CMD_PUT_ISF_COMP: u8 = 0x06;
const CMD_PUT_ISF_CALL: u8 = 0x07;
const CMD_PUT_ISF_RETURN: u8 = 0x08;
const CMD_PUT_PROP_DS: u8 = 0x0A;
const CMD_PUT_SHELL: u8 = 0x0B;
const CMD_PUT_ISF_SERIES_RETURN: u8 = 0x48;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum CommandType {
    Response = 0x00,
    ErrorResponse = 0x10,
    Na2pRequest = 0x20,
    A2pInitialRequest = 0x40,
    A2pIntermediateRequest = 0x50,
    A2pFinalRequest = 0x70,
}

impl TryFrom<u8> for CommandType {
    type Error = u8;
    fn try_from(v: u8) -> Result<Self, u8> {
        match v {
            0x00 => Ok(Self::Response),
            0x10 => Ok(Self::ErrorResponse),
            0x20 => Ok(Self::Na2pRequest),
            0x40 => Ok(Self::A2pInitialRequest),
            0x50 => Ok(Self::A2pIntermediateRequest),
            0x70 => Ok(Self::A2pFinalRequest),
            other => Err(other),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum Opcode {
    AoF = 0x00,
    AoFS = 0x01,
    InvFromFile = 0x02,
    InvFromFileSeries = 0x03,
    FileFileCollection = 0x04,
    SeriesFileCollection = 0x05,
    FileSeriesCollection = 0x06,
    SeriesSeriesCollection = 0x07,
    RequestDatastream = 0x08,
    ProposeDatastream = 0x09,
    AckDatastream = 0x0A,
    ApplicationShell = 0x0F,
}

impl TryFrom<u8> for Opcode {
    type Error = u8;
    fn try_from(v: u8) -> Result<Self, u8> {
        match v {
            0x00 => Ok(Self::AoF),
            0x01 => Ok(Self::AoFS),
            0x02 => Ok(Self::InvFromFile),
            0x03 => Ok(Self::InvFromFileSeries),
            0x04 => Ok(Self::FileFileCollection),
            0x05 => Ok(Self::SeriesFileCollection),
            0x06 => Ok(Self::FileSeriesCollection),
            0x07 => Ok(Self::SeriesSeriesCollection),
            0x08 => Ok(Self::RequestDatastream),
            0x09 => Ok(Self::ProposeDatastream),
            0x0A => Ok(Self::AckDatastream),
            0x0F => Ok(Self::ApplicationShell),
            other => Err(other),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum ComparisonType {
    NonNull = 0x00,
    Arithmetic = 0x20,
    StrTokSearch = 0x40,
    Custom = 0x60,
}

impl TryFrom<u8> for ComparisonType {
    type Error = u8;
    fn try_from(v: u8) -> Result<Self, u8> {
        match v {
            0x00 => Ok(Self::NonNull),
            0x20 => Ok(Self::Arithmetic),
            0x40 => Ok(Self::StrTokSearch),
            0x60 => Ok(Self::Custom),
            other => Err(other),
        }
    }
}

#[derive(Debug, Clone, PartialEq)]
pub enum QueryMessage {
    PutCommand {
        command_type: u8,
        opcode: u8,
        cmd_ext: u8,
    },
    PutDialog {
        resp_timeout: u16,
        resp_chan_list: Vec<u8>,
    },
    PutQuery {
        masked: bool,
        comp_type: u8,
        comp_param: u8,
        comp_mask: Vec<u8>,
        comp_value: Vec<u8>,
    },
    PutAck {
        id_length: u8,
        device_ids: Vec<Vec<u8>>,
    },
    PutError {
        error_code: u8,
        sub_code: u8,
        error_data: Vec<u8>,
    },
    PutIsfComp {
        series: bool,
        id: u8,
        offset: u16,
    },
    PutIsfCall {
        series: bool,
        id: u8,
        max_return: u16,
        offset: u16,
    },
    IsfFileReturn {
        file_id: u8,
        offset: u8,
        data: Vec<u8>,
    },
    IsfSeriesReturn {
        series_id: u8,
        series_length: u8,
        offset: u16,
        series_data: Vec<u8>,
        content_data: Vec<u8>,
    },
    PutPropDs {
        stream_data: Vec<u8>,
        alp_msg: Vec<u8>,
    },
    PutShell {
        source_port: u8,
        dest_port: u8,
        shell_data: Vec<u8>,
    },
    Response {
        status: u8,
        txq_length: u16,
    },
}

impl QueryMessage {
    pub fn parse(cmd: u8, payload: &[u8]) -> Result<Self, AlpError> {
        match cmd {
            CMD_PUT_CMD => {
                if payload.len() < 3 {
                    return Err(AlpError::PayloadTooShort { needed: 3, got: payload.len() });
                }
                Ok(Self::PutCommand {
                    command_type: payload[0],
                    opcode: payload[1],
                    cmd_ext: payload[2],
                })
            }
            CMD_PUT_DIALOG => {
                if payload.len() < 3 {
                    return Err(AlpError::PayloadTooShort { needed: 3, got: payload.len() });
                }
                let resp_timeout = u16::from_be_bytes([payload[0], payload[1]]);
                let chan_count = payload[2] as usize;
                let resp_chan_list = if chan_count > 0 && payload.len() >= 3 + chan_count {
                    payload[3..3 + chan_count].to_vec()
                } else {
                    vec![]
                };
                Ok(Self::PutDialog { resp_timeout, resp_chan_list })
            }
            CMD_PUT_QUERY => {
                if payload.len() < 2 {
                    return Err(AlpError::PayloadTooShort { needed: 2, got: payload.len() });
                }
                let flags = payload[0];
                let masked = flags & 0x80 != 0;
                let comp_type = flags & 0x60;
                let comp_param = flags & 0x1F;
                let length = payload[1] as usize;
                let (comp_mask, comp_value) = if masked {
                    if payload.len() < 2 + length * 2 {
                        return Err(AlpError::PayloadTooShort { needed: 2 + length * 2, got: payload.len() });
                    }
                    (payload[2..2 + length].to_vec(), payload[2 + length..2 + length * 2].to_vec())
                } else {
                    if payload.len() < 2 + length {
                        return Err(AlpError::PayloadTooShort { needed: 2 + length, got: payload.len() });
                    }
                    (vec![], payload[2..2 + length].to_vec())
                };
                Ok(Self::PutQuery { masked, comp_type, comp_param, comp_mask, comp_value })
            }
            CMD_PUT_ACK => {
                if payload.len() < 2 {
                    return Err(AlpError::PayloadTooShort { needed: 2, got: payload.len() });
                }
                let count = payload[0] as usize;
                let id_length = payload[1];
                let id_len = id_length as usize;
                let mut device_ids = Vec::with_capacity(count);
                let mut pos = 2;
                for _ in 0..count {
                    if pos + id_len > payload.len() {
                        break;
                    }
                    device_ids.push(payload[pos..pos + id_len].to_vec());
                    pos += id_len;
                }
                Ok(Self::PutAck { id_length, device_ids })
            }
            CMD_PUT_ERROR => {
                if payload.len() < 2 {
                    return Err(AlpError::PayloadTooShort { needed: 2, got: payload.len() });
                }
                Ok(Self::PutError {
                    error_code: payload[0],
                    sub_code: payload[1],
                    error_data: payload[2..].to_vec(),
                })
            }
            CMD_PUT_ISF_COMP => {
                if payload.len() < 4 {
                    return Err(AlpError::PayloadTooShort { needed: 4, got: payload.len() });
                }
                Ok(Self::PutIsfComp {
                    series: payload[0] > 0,
                    id: payload[1],
                    offset: u16::from_be_bytes([payload[2], payload[3]]),
                })
            }
            CMD_PUT_ISF_CALL => {
                if payload.len() < 6 {
                    return Err(AlpError::PayloadTooShort { needed: 6, got: payload.len() });
                }
                Ok(Self::PutIsfCall {
                    series: payload[0] > 0,
                    id: payload[1],
                    max_return: u16::from_be_bytes([payload[2], payload[3]]),
                    offset: u16::from_be_bytes([payload[4], payload[5]]),
                })
            }
            CMD_PUT_ISF_RETURN => {
                if payload.len() < 3 {
                    return Err(AlpError::PayloadTooShort { needed: 3, got: payload.len() });
                }
                let file_id = payload[0];
                let offset = payload[1];
                let length = payload[2] as usize;
                let data = if payload.len() >= 3 + length {
                    payload[3..3 + length].to_vec()
                } else {
                    payload[3..].to_vec()
                };
                Ok(Self::IsfFileReturn { file_id, offset, data })
            }
            CMD_PUT_ISF_SERIES_RETURN => {
                if payload.len() < 6 {
                    return Err(AlpError::PayloadTooShort { needed: 6, got: payload.len() });
                }
                let series_id = payload[0];
                let series_length = payload[1];
                let offset = u16::from_be_bytes([payload[2], payload[3]]);
                let content_length = u16::from_be_bytes([payload[4], payload[5]]) as usize;
                let series_data = payload[6..6 + series_length as usize].to_vec();
                let content_data = if payload.len() >= 6 + series_length as usize + content_length {
                    payload[payload.len() - content_length..].to_vec()
                } else {
                    vec![]
                };
                Ok(Self::IsfSeriesReturn { series_id, series_length, offset, series_data, content_data })
            }
            CMD_PUT_PROP_DS => {
                if payload.len() < 3 {
                    return Err(AlpError::PayloadTooShort { needed: 3, got: payload.len() });
                }
                let stream_len = u16::from_be_bytes([payload[0], payload[1]]) as usize;
                let stream_data = payload[2..2 + stream_len].to_vec();
                let has_alp = payload.get(2 + stream_len).copied().unwrap_or(0) != 0;
                let alp_msg = if has_alp && payload.len() > 3 + stream_len {
                    payload[3 + stream_len..].to_vec()
                } else {
                    vec![]
                };
                Ok(Self::PutPropDs { stream_data, alp_msg })
            }
            CMD_PUT_SHELL => {
                if payload.len() < 3 {
                    return Err(AlpError::PayloadTooShort { needed: 3, got: payload.len() });
                }
                let source_port = payload[0];
                let dest_port = payload[1];
                let length = payload[2] as usize;
                let shell_data = if payload.len() >= 3 + length {
                    payload[3..3 + length].to_vec()
                } else {
                    payload[3..].to_vec()
                };
                Ok(Self::PutShell { source_port, dest_port, shell_data })
            }
            _ => {
                // Query response: status + TXQ length
                if payload.len() >= 3 {
                    Ok(Self::Response {
                        status: payload[0],
                        txq_length: u16::from_be_bytes([payload[1], payload[2]]),
                    })
                } else if payload.len() >= 1 {
                    Ok(Self::Response {
                        status: payload[0],
                        txq_length: 0xFFFF,
                    })
                } else {
                    Err(AlpError::UnknownCommand(cmd))
                }
            }
        }
    }

    pub fn to_parts(&self) -> (u8, Vec<u8>) {
        match self {
            Self::PutCommand { command_type, opcode, cmd_ext } => {
                (CMD_PUT_CMD, vec![*command_type, *opcode, *cmd_ext])
            }
            Self::PutDialog { resp_timeout, resp_chan_list } => {
                let mut buf = Vec::with_capacity(3 + resp_chan_list.len());
                buf.extend_from_slice(&resp_timeout.to_be_bytes());
                buf.push(resp_chan_list.len() as u8);
                buf.extend_from_slice(resp_chan_list);
                (CMD_PUT_DIALOG, buf)
            }
            Self::PutQuery { masked, comp_type, comp_param, comp_mask, comp_value } => {
                let mut buf = Vec::new();
                let flags = if *masked { 0x80 } else { 0x00 } | comp_type | comp_param;
                buf.push(flags);
                buf.push(comp_value.len() as u8);
                if *masked {
                    buf.extend_from_slice(comp_mask);
                }
                buf.extend_from_slice(comp_value);
                (CMD_PUT_QUERY, buf)
            }
            Self::PutAck { id_length, device_ids } => {
                let mut buf = Vec::with_capacity(2 + device_ids.len() * *id_length as usize);
                buf.push(device_ids.len() as u8);
                buf.push(*id_length);
                for id in device_ids {
                    buf.extend_from_slice(id);
                }
                (CMD_PUT_ACK, buf)
            }
            Self::PutError { error_code, sub_code, error_data } => {
                let mut buf = Vec::with_capacity(2 + error_data.len());
                buf.push(*error_code);
                buf.push(*sub_code);
                buf.extend_from_slice(error_data);
                (CMD_PUT_ERROR, buf)
            }
            Self::PutIsfComp { series, id, offset } => {
                let mut buf = Vec::with_capacity(4);
                buf.push(if *series { 1 } else { 0 });
                buf.push(*id);
                buf.extend_from_slice(&offset.to_be_bytes());
                (CMD_PUT_ISF_COMP, buf)
            }
            Self::PutIsfCall { series, id, max_return, offset } => {
                let mut buf = Vec::with_capacity(6);
                buf.push(if *series { 1 } else { 0 });
                buf.push(*id);
                buf.extend_from_slice(&max_return.to_be_bytes());
                buf.extend_from_slice(&offset.to_be_bytes());
                (CMD_PUT_ISF_CALL, buf)
            }
            Self::IsfFileReturn { file_id, offset, data } => {
                let mut buf = Vec::with_capacity(3 + data.len());
                buf.push(*file_id);
                buf.push(*offset);
                buf.push(data.len() as u8);
                buf.extend_from_slice(data);
                (CMD_PUT_ISF_RETURN, buf)
            }
            Self::IsfSeriesReturn { series_id, series_length, offset, series_data, content_data } => {
                let mut buf = Vec::new();
                buf.push(*series_id);
                buf.push(*series_length);
                buf.extend_from_slice(&offset.to_be_bytes());
                buf.extend_from_slice(&(content_data.len() as u16).to_be_bytes());
                buf.extend_from_slice(series_data);
                buf.extend_from_slice(content_data);
                (CMD_PUT_ISF_SERIES_RETURN, buf)
            }
            Self::PutPropDs { stream_data, alp_msg } => {
                let mut buf = Vec::new();
                buf.extend_from_slice(&(stream_data.len() as u16).to_be_bytes());
                buf.extend_from_slice(stream_data);
                if alp_msg.is_empty() {
                    buf.push(0);
                } else {
                    buf.push(1);
                    buf.extend_from_slice(alp_msg);
                }
                (CMD_PUT_PROP_DS, buf)
            }
            Self::PutShell { source_port, dest_port, shell_data } => {
                let mut buf = Vec::with_capacity(3 + shell_data.len());
                buf.push(*source_port);
                buf.push(*dest_port);
                buf.push(shell_data.len() as u8);
                buf.extend_from_slice(shell_data);
                (CMD_PUT_SHELL, buf)
            }
            Self::Response { status, txq_length } => {
                let mut buf = Vec::with_capacity(3);
                buf.push(*status);
                buf.extend_from_slice(&txq_length.to_be_bytes());
                (0x00, buf)
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn put_command_roundtrip() {
        let msg = QueryMessage::PutCommand {
            command_type: CommandType::A2pInitialRequest as u8,
            opcode: Opcode::ApplicationShell as u8,
            cmd_ext: 0x00,
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = QueryMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn put_dialog_roundtrip() {
        let msg = QueryMessage::PutDialog {
            resp_timeout: 500,
            resp_chan_list: vec![0x07],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = QueryMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn put_query_masked_roundtrip() {
        let msg = QueryMessage::PutQuery {
            masked: true,
            comp_type: ComparisonType::Arithmetic as u8,
            comp_param: 1,
            comp_mask: vec![0xFF],
            comp_value: vec![0x42],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = QueryMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn put_query_unmasked_roundtrip() {
        let msg = QueryMessage::PutQuery {
            masked: false,
            comp_type: ComparisonType::NonNull as u8,
            comp_param: 0,
            comp_mask: vec![],
            comp_value: vec![0x01, 0x02],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = QueryMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn put_ack_roundtrip() {
        let msg = QueryMessage::PutAck {
            id_length: 2,
            device_ids: vec![vec![0x01, 0x02], vec![0x03, 0x04]],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = QueryMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn put_error_roundtrip() {
        let msg = QueryMessage::PutError {
            error_code: 0x01,
            sub_code: 0x02,
            error_data: vec![0xAA],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = QueryMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn put_isf_comp_roundtrip() {
        let msg = QueryMessage::PutIsfComp { series: true, id: 0x05, offset: 0x0100 };
        let (cmd, payload) = msg.to_parts();
        let parsed = QueryMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn put_isf_call_roundtrip() {
        let msg = QueryMessage::PutIsfCall { series: false, id: 0x01, max_return: 256, offset: 0 };
        let (cmd, payload) = msg.to_parts();
        let parsed = QueryMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn put_shell_roundtrip() {
        let msg = QueryMessage::PutShell {
            source_port: 0x10, dest_port: 0x11, shell_data: vec![0xDE, 0xAD],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = QueryMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn put_prop_ds_roundtrip() {
        let msg = QueryMessage::PutPropDs {
            stream_data: vec![0x01, 0x02],
            alp_msg: vec![0x03],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = QueryMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn isf_file_return_roundtrip() {
        let msg = QueryMessage::IsfFileReturn {
            file_id: 0x01, offset: 0x00, data: vec![0xAA, 0xBB, 0xCC],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = QueryMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }
}
