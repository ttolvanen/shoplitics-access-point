#[derive(Debug, Clone)]
pub struct FirmwareSegment {
    pub address: u16,
    pub data: Vec<u8>,
}

#[derive(Debug, Clone)]
pub struct Firmware {
    pub segments: Vec<FirmwareSegment>,
}

#[derive(Debug, thiserror::Error)]
pub enum FirmwareError {
    #[error("missing end marker 'q'")]
    MissingEndMarker,
    #[error("invalid address: {0}")]
    InvalidAddress(String),
    #[error("invalid data byte: {0}")]
    InvalidByte(String),
    #[error("empty firmware")]
    Empty,
}

impl Firmware {
    /// Parse TI text format into firmware segments.
    ///
    /// TI text format:
    /// ```text
    /// @8000
    /// 31 40 00 20 B2 40 80 5A
    /// ...
    /// @FFFE
    /// 00 80
    /// q
    /// ```
    pub fn from_ti_text(input: &str) -> Result<Self, FirmwareError> {
        let mut segments: Vec<FirmwareSegment> = Vec::new();
        let mut current_segment: Option<FirmwareSegment> = None;
        let mut found_end = false;

        for line in input.lines() {
            let line = line.trim();
            if line.is_empty() {
                continue;
            }

            if line == "q" || line == "Q" {
                found_end = true;
                if let Some(seg) = current_segment.take() {
                    if !seg.data.is_empty() {
                        segments.push(seg);
                    }
                }
                break;
            }

            if let Some(addr_str) = line.strip_prefix('@') {
                if let Some(seg) = current_segment.take() {
                    if !seg.data.is_empty() {
                        segments.push(seg);
                    }
                }
                let address = u16::from_str_radix(addr_str, 16)
                    .map_err(|_| FirmwareError::InvalidAddress(addr_str.to_string()))?;
                current_segment = Some(FirmwareSegment {
                    address,
                    data: Vec::new(),
                });
            } else if let Some(ref mut seg) = current_segment {
                for hex_byte in line.split_whitespace() {
                    let byte = u8::from_str_radix(hex_byte, 16)
                        .map_err(|_| FirmwareError::InvalidByte(hex_byte.to_string()))?;
                    seg.data.push(byte);
                }
            }
        }

        if !found_end {
            return Err(FirmwareError::MissingEndMarker);
        }

        if segments.is_empty() {
            return Err(FirmwareError::Empty);
        }

        Ok(Firmware { segments })
    }

    /// Serialize to the binary format used by CC430_fwUpdate.
    ///
    /// Format: "CC4" header + segments\[addr_be_u16 + length_be_u16 + data\] + \[0,0,0,0\]
    pub fn to_binary(&self) -> Vec<u8> {
        let mut out = Vec::new();
        out.extend_from_slice(b"CC4");
        for seg in &self.segments {
            let len = seg.data.len() as u16;
            out.push((seg.address >> 8) as u8);
            out.push((seg.address & 0xFF) as u8);
            out.push((len >> 8) as u8);
            out.push((len & 0xFF) as u8);
            out.extend_from_slice(&seg.data);
        }
        out.extend_from_slice(&[0x00, 0x00, 0x00, 0x00]);
        out
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parse_simple_ti_text() {
        let input = "@8000\n31 40 00 20\nq\n";
        let fw = Firmware::from_ti_text(input).unwrap();
        assert_eq!(fw.segments.len(), 1);
        assert_eq!(fw.segments[0].address, 0x8000);
        assert_eq!(fw.segments[0].data, vec![0x31, 0x40, 0x00, 0x20]);
    }

    #[test]
    fn parse_multi_segment() {
        let input = "@8000\n31 40 00 20\n@FFFE\n00 80\nq\n";
        let fw = Firmware::from_ti_text(input).unwrap();
        assert_eq!(fw.segments.len(), 2);
        assert_eq!(fw.segments[0].address, 0x8000);
        assert_eq!(fw.segments[0].data, vec![0x31, 0x40, 0x00, 0x20]);
        assert_eq!(fw.segments[1].address, 0xFFFE);
        assert_eq!(fw.segments[1].data, vec![0x00, 0x80]);
    }

    #[test]
    fn missing_end_marker_error() {
        let input = "@8000\n31 40 00 20\n";
        let result = Firmware::from_ti_text(input);
        assert!(matches!(result, Err(FirmwareError::MissingEndMarker)));
    }

    #[test]
    fn to_binary_roundtrip() {
        let input = "@8000\n31 40 00 20\n@FFFE\n00 80\nq\n";
        let fw = Firmware::from_ti_text(input).unwrap();
        let binary = fw.to_binary();

        // "CC4" header
        assert_eq!(&binary[0..3], b"CC4");

        // First segment: addr=0x8000, len=4, data=[0x31, 0x40, 0x00, 0x20]
        assert_eq!(binary[3], 0x80); // addr hi
        assert_eq!(binary[4], 0x00); // addr lo
        assert_eq!(binary[5], 0x00); // len hi
        assert_eq!(binary[6], 0x04); // len lo
        assert_eq!(&binary[7..11], &[0x31, 0x40, 0x00, 0x20]);

        // Second segment: addr=0xFFFE, len=2, data=[0x00, 0x80]
        assert_eq!(binary[11], 0xFF); // addr hi
        assert_eq!(binary[12], 0xFE); // addr lo
        assert_eq!(binary[13], 0x00); // len hi
        assert_eq!(binary[14], 0x02); // len lo
        assert_eq!(&binary[15..17], &[0x00, 0x80]);

        // Terminator
        assert_eq!(&binary[17..21], &[0x00, 0x00, 0x00, 0x00]);
        assert_eq!(binary.len(), 21);
    }

    #[test]
    fn empty_input_error() {
        let result = Firmware::from_ti_text("");
        assert!(matches!(result, Err(FirmwareError::MissingEndMarker)));

        // Just 'q' with no segments
        let result = Firmware::from_ti_text("q\n");
        assert!(matches!(result, Err(FirmwareError::Empty)));
    }
}
