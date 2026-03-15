use crate::crc16;

const HEADER_LEN: usize = 6;
const FOOTER_LEN: usize = 4;
const DEFAULT_FLAGS: u8 = 0xDD; // MB | ME | SR | IL | TNF_Unknown

#[derive(Debug, Clone, PartialEq)]
pub struct MpipeFrame {
    pub flags: u8,
    pub directive_id: u8,
    pub directive_cmd: u8,
    pub payload: Vec<u8>,
    pub seq_num: u16,
    pub crc: u16,
}

#[derive(Debug, thiserror::Error)]
pub enum FrameError {
    #[error("data too short: need {needed} bytes, got {got}")]
    TooShort { needed: usize, got: usize },
    #[error("invalid start bytes")]
    InvalidStartBytes,
    #[error("CRC mismatch: expected {expected:#06x}, got {got:#06x}")]
    CrcMismatch { expected: u16, got: u16 },
    #[error("payload length mismatch")]
    PayloadLengthMismatch,
}

impl MpipeFrame {
    pub fn new(directive_id: u8, directive_cmd: u8, respond: bool, payload: Vec<u8>) -> Self {
        let cmd = if respond {
            directive_cmd | 0x80
        } else {
            directive_cmd & 0x7F
        };
        let mut frame = Self {
            flags: DEFAULT_FLAGS,
            directive_id,
            directive_cmd: cmd,
            payload,
            seq_num: 0,
            crc: 0,
        };
        frame.update_crc();
        frame
    }

    pub fn to_bytes(&self) -> Vec<u8> {
        let payload_len = self.payload.len() as u8;
        let mut buf = Vec::with_capacity(HEADER_LEN + self.payload.len() + FOOTER_LEN);

        // Header
        buf.push(self.flags);
        buf.push(0); // type_length
        buf.push(payload_len);
        buf.push(2); // id_length
        buf.push(self.directive_id);
        buf.push(self.directive_cmd);

        // Payload
        buf.extend_from_slice(&self.payload);

        // Footer
        buf.extend_from_slice(&self.seq_num.to_be_bytes());
        buf.extend_from_slice(&self.crc.to_be_bytes());

        buf
    }

    pub fn from_bytes(data: &[u8]) -> Result<Self, FrameError> {
        if data.len() < HEADER_LEN + FOOTER_LEN {
            return Err(FrameError::TooShort {
                needed: HEADER_LEN + FOOTER_LEN,
                got: data.len(),
            });
        }

        if !Self::is_valid_start(data) {
            return Err(FrameError::InvalidStartBytes);
        }

        let payload_length = data[2] as usize;
        let total = HEADER_LEN + payload_length + FOOTER_LEN;

        if data.len() < total {
            return Err(FrameError::TooShort {
                needed: total,
                got: data.len(),
            });
        }

        let payload = data[HEADER_LEN..HEADER_LEN + payload_length].to_vec();

        let footer_start = HEADER_LEN + payload_length;
        let seq_num = u16::from_be_bytes([data[footer_start], data[footer_start + 1]]);
        let crc = u16::from_be_bytes([data[footer_start + 2], data[footer_start + 3]]);

        let frame = Self {
            flags: data[0],
            directive_id: data[4],
            directive_cmd: data[5],
            payload,
            seq_num,
            crc,
        };

        let expected_crc = frame.calculate_crc();
        if crc != expected_crc {
            return Err(FrameError::CrcMismatch {
                expected: expected_crc,
                got: crc,
            });
        }

        Ok(frame)
    }

    pub fn calculate_crc(&self) -> u16 {
        let payload_len = self.payload.len() as u8;
        let mut buf = Vec::with_capacity(HEADER_LEN + self.payload.len() + 2);

        // Header
        buf.push(self.flags);
        buf.push(0);
        buf.push(payload_len);
        buf.push(2);
        buf.push(self.directive_id);
        buf.push(self.directive_cmd);

        // Payload
        buf.extend_from_slice(&self.payload);

        // Sequence number
        buf.extend_from_slice(&self.seq_num.to_be_bytes());

        crc16::checksum(&buf)
    }

    pub fn check_crc(&self) -> bool {
        self.crc == self.calculate_crc()
    }

    pub fn update_crc(&mut self) {
        self.crc = self.calculate_crc();
    }

    pub fn is_message_begin(&self) -> bool {
        self.flags & 0x80 != 0
    }

    pub fn is_message_end(&self) -> bool {
        self.flags & 0x40 != 0
    }

    pub fn is_chunked(&self) -> bool {
        self.flags & 0x20 != 0
    }

    pub fn tnf(&self) -> u8 {
        self.flags & 0x07
    }

    pub fn command(&self) -> u8 {
        self.directive_cmd & 0x7F
    }

    pub fn respond(&self) -> bool {
        self.directive_cmd & 0x80 != 0
    }

    pub fn is_valid_start(data: &[u8]) -> bool {
        if data.len() < 4 {
            return false;
        }
        let flags_ok = (data[0] & 0x1F) == 0x1D || (data[0] & 0x9F) == 0x16;
        let type_length_ok = data[1] == 0;
        let id_length_ok = data[3] == 2;
        flags_ok && type_length_ok && id_length_ok
    }

    pub fn len(&self) -> usize {
        HEADER_LEN + self.payload.len() + FOOTER_LEN
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn roundtrip() {
        let frame = MpipeFrame::new(0x01, 0x02, false, vec![0xAA, 0xBB, 0xCC]);
        let bytes = frame.to_bytes();
        let parsed = MpipeFrame::from_bytes(&bytes).unwrap();
        assert_eq!(frame, parsed);
    }

    #[test]
    fn roundtrip_with_respond() {
        let frame = MpipeFrame::new(0x05, 0x10, true, vec![0x01]);
        let bytes = frame.to_bytes();
        let parsed = MpipeFrame::from_bytes(&bytes).unwrap();
        assert_eq!(frame, parsed);
        assert!(parsed.respond());
        assert_eq!(parsed.command(), 0x10);
    }

    #[test]
    fn crc_mismatch_on_corruption() {
        let frame = MpipeFrame::new(0x01, 0x02, false, vec![0xAA, 0xBB]);
        let mut bytes = frame.to_bytes();
        // Corrupt a payload byte
        bytes[HEADER_LEN] ^= 0xFF;
        let result = MpipeFrame::from_bytes(&bytes);
        assert!(matches!(result, Err(FrameError::CrcMismatch { .. })));
    }

    #[test]
    fn check_crc_detects_modification() {
        let mut frame = MpipeFrame::new(0x01, 0x02, false, vec![0xAA]);
        assert!(frame.check_crc());
        frame.payload[0] = 0xBB;
        assert!(!frame.check_crc());
        frame.update_crc();
        assert!(frame.check_crc());
    }

    #[test]
    fn valid_start_bytes() {
        // Default flags 0xDD: 0xDD & 0x1F = 0x1D ✓
        assert!(MpipeFrame::is_valid_start(&[0xDD, 0x00, 0x03, 0x02]));
        // 0x16 pattern: 0x16 & 0x9F = 0x16 ✓
        assert!(MpipeFrame::is_valid_start(&[0x16, 0x00, 0x03, 0x02]));
        // With bits 6+5 set: 0x76 & 0x9F = 0x16 ✓
        assert!(MpipeFrame::is_valid_start(&[0x76, 0x00, 0x03, 0x02]));
    }

    #[test]
    fn invalid_start_bytes() {
        // Wrong flags
        assert!(!MpipeFrame::is_valid_start(&[0x00, 0x00, 0x03, 0x02]));
        // Wrong type_length
        assert!(!MpipeFrame::is_valid_start(&[0xDD, 0x01, 0x03, 0x02]));
        // Wrong id_length
        assert!(!MpipeFrame::is_valid_start(&[0xDD, 0x00, 0x03, 0x03]));
        // Too short
        assert!(!MpipeFrame::is_valid_start(&[0xDD, 0x00]));
    }

    #[test]
    fn default_flags() {
        let frame = MpipeFrame::new(0x00, 0x00, false, vec![]);
        assert_eq!(frame.flags, 0xDD);
        assert!(frame.is_message_begin());
        assert!(frame.is_message_end());
        assert!(!frame.is_chunked());
        assert_eq!(frame.tnf(), 0x05);
    }

    #[test]
    fn respond_bit() {
        let frame_no_respond = MpipeFrame::new(0x01, 0x42, false, vec![]);
        assert!(!frame_no_respond.respond());
        assert_eq!(frame_no_respond.command(), 0x42);

        let frame_respond = MpipeFrame::new(0x01, 0x42, true, vec![]);
        assert!(frame_respond.respond());
        assert_eq!(frame_respond.command(), 0x42);
    }

    #[test]
    fn frame_length() {
        let frame = MpipeFrame::new(0x01, 0x02, false, vec![0xAA, 0xBB, 0xCC]);
        // 6 header + 3 payload + 4 footer = 13
        assert_eq!(frame.len(), 13);
        assert_eq!(frame.to_bytes().len(), 13);
    }

    #[test]
    fn empty_payload() {
        let frame = MpipeFrame::new(0x01, 0x02, false, vec![]);
        let bytes = frame.to_bytes();
        assert_eq!(bytes.len(), 10); // 6 + 0 + 4
        let parsed = MpipeFrame::from_bytes(&bytes).unwrap();
        assert_eq!(frame, parsed);
    }

    #[test]
    fn too_short_error() {
        let result = MpipeFrame::from_bytes(&[0xDD, 0x00]);
        assert!(matches!(result, Err(FrameError::TooShort { .. })));
    }

    #[test]
    fn invalid_start_error() {
        let result = MpipeFrame::from_bytes(&[0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00]);
        assert!(matches!(result, Err(FrameError::InvalidStartBytes)));
    }
}
