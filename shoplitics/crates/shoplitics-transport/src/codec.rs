use bytes::BytesMut;
use shoplitics_protocol::frame::{FrameError, MpipeFrame};
use tokio_util::codec::{Decoder, Encoder};

const HEADER_LEN: usize = 6;
const FOOTER_LEN: usize = 4;

pub struct MpipeCodec {
    seq_num: u16,
}

impl MpipeCodec {
    pub fn new() -> Self {
        Self { seq_num: 0 }
    }
}

impl Default for MpipeCodec {
    fn default() -> Self {
        Self::new()
    }
}

impl Decoder for MpipeCodec {
    type Item = MpipeFrame;
    type Error = std::io::Error;

    fn decode(&mut self, src: &mut BytesMut) -> Result<Option<Self::Item>, Self::Error> {
        // Search for valid start bytes, discarding invalid leading bytes
        let mut skip = 0;
        while skip + 4 <= src.len() {
            if MpipeFrame::is_valid_start(&src[skip..]) {
                break;
            }
            skip += 1;
        }

        if skip > 0 {
            if skip + 4 > src.len() {
                // No valid start found in scannable region
                // Keep up to 3 trailing bytes (might be partial start)
                let discard = if src.len() >= 3 { skip.min(src.len() - 3) } else { 0 };
                if discard > 0 {
                    tracing::warn!(bytes = discard, "discarding invalid bytes from buffer");
                    let _ = src.split_to(discard);
                }
                return Ok(None);
            }
            tracing::warn!(bytes = skip, "discarding invalid leading bytes");
            let _ = src.split_to(skip);
        }

        // Need at least 4 bytes to check start + get payload length
        if src.len() < 4 {
            return Ok(None);
        }

        // We have valid start bytes; get payload length from byte[2]
        let payload_len = src[2] as usize;
        let total = HEADER_LEN + payload_len + FOOTER_LEN;

        if src.len() < total {
            src.reserve(total - src.len());
            return Ok(None);
        }

        let frame_bytes = src.split_to(total);

        match MpipeFrame::from_bytes(&frame_bytes) {
            Ok(frame) => Ok(Some(frame)),
            Err(FrameError::CrcMismatch { expected, got }) => {
                tracing::warn!(
                    expected = format!("{:#06x}", expected),
                    got = format!("{:#06x}", got),
                    "CRC mismatch, skipping frame"
                );
                Ok(None)
            }
            Err(e) => Err(std::io::Error::new(std::io::ErrorKind::InvalidData, e)),
        }
    }
}

impl Encoder<MpipeFrame> for MpipeCodec {
    type Error = std::io::Error;

    fn encode(&mut self, mut item: MpipeFrame, dst: &mut BytesMut) -> Result<(), Self::Error> {
        item.seq_num = self.seq_num;
        self.seq_num = self.seq_num.wrapping_add(1);
        item.update_crc();
        dst.extend_from_slice(&item.to_bytes());
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn make_valid_frame() -> MpipeFrame {
        MpipeFrame::new(0x01, 0x02, false, vec![0xAA, 0xBB, 0xCC])
    }

    #[test]
    fn decode_complete_frame() {
        let mut codec = MpipeCodec::new();
        let frame = make_valid_frame();
        let bytes = frame.to_bytes();
        let mut buf = BytesMut::from(&bytes[..]);

        let result = codec.decode(&mut buf).unwrap();
        assert_eq!(result, Some(frame));
        assert!(buf.is_empty());
    }

    #[test]
    fn decode_partial_frame() {
        let mut codec = MpipeCodec::new();
        let frame = make_valid_frame();
        let bytes = frame.to_bytes();

        // Feed first half
        let split_at = bytes.len() / 2;
        let mut buf = BytesMut::from(&bytes[..split_at]);
        let result = codec.decode(&mut buf).unwrap();
        assert_eq!(result, None);

        // Feed the rest
        buf.extend_from_slice(&bytes[split_at..]);
        let result = codec.decode(&mut buf).unwrap();
        assert_eq!(result, Some(frame));
    }

    #[test]
    fn decode_skips_garbage() {
        let mut codec = MpipeCodec::new();
        let frame = make_valid_frame();
        let bytes = frame.to_bytes();

        let mut buf = BytesMut::new();
        buf.extend_from_slice(&[0x00, 0xFF, 0x42, 0x13, 0x37]); // garbage
        buf.extend_from_slice(&bytes);

        // May need multiple decode calls to skip garbage then parse frame
        let mut result = None;
        for _ in 0..3 {
            if let Some(f) = codec.decode(&mut buf).unwrap() {
                result = Some(f);
                break;
            }
        }
        assert_eq!(result, Some(frame));
    }

    #[test]
    fn decode_empty_buffer() {
        let mut codec = MpipeCodec::new();
        let mut buf = BytesMut::new();
        let result = codec.decode(&mut buf).unwrap();
        assert_eq!(result, None);
    }

    #[test]
    fn encode_sets_sequence_number() {
        let mut codec = MpipeCodec::new();
        let frame1 = make_valid_frame();
        let frame2 = make_valid_frame();

        let mut dst1 = BytesMut::new();
        codec.encode(frame1, &mut dst1).unwrap();

        let mut dst2 = BytesMut::new();
        codec.encode(frame2, &mut dst2).unwrap();

        // Parse back to check sequence numbers
        let parsed1 = MpipeFrame::from_bytes(&dst1).unwrap();
        let parsed2 = MpipeFrame::from_bytes(&dst2).unwrap();
        assert_eq!(parsed1.seq_num, 0);
        assert_eq!(parsed2.seq_num, 1);
    }

    #[test]
    fn encode_decode_roundtrip() {
        let mut encoder = MpipeCodec::new();
        let mut decoder = MpipeCodec::new();

        let frame = make_valid_frame();
        let mut buf = BytesMut::new();
        encoder.encode(frame.clone(), &mut buf).unwrap();

        let decoded = decoder.decode(&mut buf).unwrap().unwrap();
        assert_eq!(decoded.directive_id, frame.directive_id);
        assert_eq!(decoded.directive_cmd, frame.directive_cmd);
        assert_eq!(decoded.payload, frame.payload);
        assert_eq!(decoded.seq_num, 0);
        assert!(decoded.check_crc());
    }

    #[test]
    fn decode_crc_failure() {
        let mut codec = MpipeCodec::new();
        let frame = make_valid_frame();
        let mut bytes = frame.to_bytes();

        // Corrupt a payload byte (after header, before footer)
        bytes[HEADER_LEN] ^= 0xFF;

        let mut buf = BytesMut::from(&bytes[..]);
        let result = codec.decode(&mut buf).unwrap();
        // CRC mismatch should cause the frame to be skipped
        assert_eq!(result, None);
        // Buffer should be consumed (the bad frame bytes were split off)
        assert!(buf.is_empty());
    }
}
