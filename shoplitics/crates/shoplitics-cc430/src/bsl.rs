/// BSL CRC (different from MPipe CRC!)
///
/// Custom CRC-16 used by the CC430 BSL protocol. Computed over the payload
/// (command + address + data) only, NOT over the header or length bytes.
pub fn bsl_crc(data: &[u8]) -> u16 {
    let mut crc: u16 = 0xFFFF;
    for &byte in data {
        let x = ((crc >> 8) ^ byte as u16) & 0xFF;
        let x = x ^ (x >> 4);
        crc = (crc << 8) ^ (x << 12) ^ (x << 5) ^ x;
    }
    crc
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum BslCommand {
    RxDataBlock = 0x10,
    RxDataBlockFast = 0x1B,
    RxPassword = 0x11,
    EraseSegment = 0x12,
    UnlockLockInfo = 0x13,
    MassErase = 0x15,
    CrcCheck = 0x16,
    LoadPc = 0x17,
    TxDataBlock = 0x18,
    TxBslVersion = 0x19,
    TxBufSize = 0x1A,
}

pub const BLOCK_SIZE: usize = 64;

const HEADER: u8 = 0x80;

/// Build a BSL frame with no payload and no address.
///
/// Used by: MASS_ERASE, TX_BSL_VERSION, TX_BUF_SIZE
/// Format: [0x80, 0x01, 0x00, cmd, crc_lo, crc_hi]
pub fn frame_no_payload_no_addr(cmd: BslCommand) -> Vec<u8> {
    let payload = [cmd as u8];
    let crc = bsl_crc(&payload);
    vec![
        HEADER,
        0x01,
        0x00,
        cmd as u8,
        (crc & 0xFF) as u8,
        (crc >> 8) as u8,
    ]
}

/// Build a BSL frame with payload but no address.
///
/// Used by: RX_PASSWORD
/// Format: [0x80, len_lo, len_hi, cmd, data..., crc_lo, crc_hi]
pub fn frame_no_addr(cmd: BslCommand, data: &[u8]) -> Vec<u8> {
    let payload_len = 1 + data.len(); // cmd + data
    let mut frame = Vec::with_capacity(3 + payload_len + 2);
    frame.push(HEADER);
    frame.push((payload_len & 0xFF) as u8);
    frame.push((payload_len >> 8) as u8);
    frame.push(cmd as u8);
    frame.extend_from_slice(data);
    let crc = bsl_crc(&frame[3..]); // CRC over cmd + data
    frame.push((crc & 0xFF) as u8);
    frame.push((crc >> 8) as u8);
    frame
}

/// Build a BSL frame with address but no payload.
///
/// Used by: ERASE_SEGMENT, LOAD_PC, CRC_CHECK
/// Format: [0x80, 0x04, 0x00, cmd, addr_lo, addr_mid, addr_hi, crc_lo, crc_hi]
pub fn frame_no_payload(cmd: BslCommand, addr: u32) -> Vec<u8> {
    let payload = [
        cmd as u8,
        (addr & 0xFF) as u8,
        ((addr >> 8) & 0xFF) as u8,
        ((addr >> 16) & 0xFF) as u8,
    ];
    let crc = bsl_crc(&payload);
    vec![
        HEADER,
        0x04,
        0x00,
        payload[0],
        payload[1],
        payload[2],
        payload[3],
        (crc & 0xFF) as u8,
        (crc >> 8) as u8,
    ]
}

/// Build a BSL frame with both address and payload (full command).
///
/// Used by: RX_DATABLK
/// Format: [0x80, len_lo, len_hi, cmd, addr_lo, addr_mid, addr_hi, data..., crc_lo, crc_hi]
pub fn frame_full(cmd: BslCommand, addr: u32, data: &[u8]) -> Vec<u8> {
    let payload_len = 1 + 3 + data.len(); // cmd + 3 addr bytes + data
    let mut frame = Vec::with_capacity(3 + payload_len + 2);
    frame.push(HEADER);
    frame.push((payload_len & 0xFF) as u8);
    frame.push((payload_len >> 8) as u8);
    frame.push(cmd as u8);
    frame.push((addr & 0xFF) as u8);
    frame.push(((addr >> 8) & 0xFF) as u8);
    frame.push(((addr >> 16) & 0xFF) as u8);
    frame.extend_from_slice(data);
    let crc = bsl_crc(&frame[3..]); // CRC over cmd + addr + data
    frame.push((crc & 0xFF) as u8);
    frame.push((crc >> 8) as u8);
    frame
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn bsl_crc_known_vector() {
        // CRC of a single MASS_ERASE command byte (0x15)
        // Manually verified step by step with u16 wrapping arithmetic:
        // init=0xFFFF, byte=0x15
        // x = ((0xFFFF >> 8) ^ 0x15) & 0xFF = 0xEA
        // x = 0xEA ^ (0xEA >> 4) = 0xEA ^ 0x0E = 0xE4
        // crc = (0xFFFF << 8) wrapping ^ (0xE4 << 12) ^ (0xE4 << 5) ^ 0xE4
        //     = 0xFF00 ^ 0x4000 ^ 0x1C80 ^ 0xE4 = 0xA364
        let crc = bsl_crc(&[0x15]);
        assert_eq!(crc, 0xA364);

        // Multi-byte: verify CRC of ERASE_SEGMENT payload [0x12, 0x00, 0x18, 0x00]
        // is consistent (non-regression)
        let crc2 = bsl_crc(&[0x12, 0x00, 0x18, 0x00]);
        assert_ne!(crc2, 0); // sanity check: CRC should not be zero for this input
    }

    #[test]
    fn frame_no_payload_no_addr_mass_erase() {
        let frame = frame_no_payload_no_addr(BslCommand::MassErase);
        assert_eq!(frame[0], 0x80); // header
        assert_eq!(frame[1], 0x01); // length lo
        assert_eq!(frame[2], 0x00); // length hi
        assert_eq!(frame[3], 0x15); // MASS_ERASE command
        let crc = bsl_crc(&[0x15]);
        assert_eq!(frame[4], (crc & 0xFF) as u8);
        assert_eq!(frame[5], (crc >> 8) as u8);
        assert_eq!(frame.len(), 6);
    }

    #[test]
    fn frame_no_addr_rx_password() {
        let password = [0xFF_u8; 32];
        let frame = frame_no_addr(BslCommand::RxPassword, &password);
        assert_eq!(frame[0], 0x80);
        assert_eq!(frame[1], 33); // 1 (cmd) + 32 (data)
        assert_eq!(frame[2], 0x00);
        assert_eq!(frame[3], 0x11); // RX_PASSWORD
        assert_eq!(&frame[4..36], &password);
        // Total: 3 header + 33 payload + 2 CRC = 38
        assert_eq!(frame.len(), 38);
        // Verify CRC
        let mut payload = vec![0x11_u8];
        payload.extend_from_slice(&password);
        let crc = bsl_crc(&payload);
        assert_eq!(frame[36], (crc & 0xFF) as u8);
        assert_eq!(frame[37], (crc >> 8) as u8);
    }

    #[test]
    fn frame_no_payload_erase_segment() {
        let frame = frame_no_payload(BslCommand::EraseSegment, 0x1800);
        assert_eq!(frame[0], 0x80);
        assert_eq!(frame[1], 0x04);
        assert_eq!(frame[2], 0x00);
        assert_eq!(frame[3], 0x12); // ERASE_SEGMENT
        assert_eq!(frame[4], 0x00); // addr lo
        assert_eq!(frame[5], 0x18); // addr mid
        assert_eq!(frame[6], 0x00); // addr hi
        let crc = bsl_crc(&[0x12, 0x00, 0x18, 0x00]);
        assert_eq!(frame[7], (crc & 0xFF) as u8);
        assert_eq!(frame[8], (crc >> 8) as u8);
        assert_eq!(frame.len(), 9);
    }

    #[test]
    fn frame_full_rx_datablk() {
        let data = [0xAA, 0xBB, 0xCC, 0xDD];
        let frame = frame_full(BslCommand::RxDataBlock, 0x8000, &data);
        assert_eq!(frame[0], 0x80);
        // payload_len = 1 + 3 + 4 = 8
        assert_eq!(frame[1], 0x08);
        assert_eq!(frame[2], 0x00);
        assert_eq!(frame[3], 0x10); // RX_DATABLK
        assert_eq!(frame[4], 0x00); // addr lo
        assert_eq!(frame[5], 0x80); // addr mid
        assert_eq!(frame[6], 0x00); // addr hi
        assert_eq!(&frame[7..11], &data);
        let crc = bsl_crc(&[0x10, 0x00, 0x80, 0x00, 0xAA, 0xBB, 0xCC, 0xDD]);
        assert_eq!(frame[11], (crc & 0xFF) as u8);
        assert_eq!(frame[12], (crc >> 8) as u8);
        assert_eq!(frame.len(), 13);
    }

    #[test]
    fn frame_lengths_correct() {
        // no_payload_no_addr: 3 header + 1 cmd + 2 crc = 6
        assert_eq!(frame_no_payload_no_addr(BslCommand::MassErase).len(), 6);

        // no_addr with 32 bytes: 3 + 1 + 32 + 2 = 38
        assert_eq!(frame_no_addr(BslCommand::RxPassword, &[0xFF; 32]).len(), 38);

        // no_payload with addr: 3 + 1 + 3 + 2 = 9
        assert_eq!(
            frame_no_payload(BslCommand::EraseSegment, 0x1800).len(),
            9
        );

        // full with 64 bytes: 3 + 1 + 3 + 64 + 2 = 73
        assert_eq!(
            frame_full(BslCommand::RxDataBlock, 0x8000, &[0; 64]).len(),
            73
        );
    }
}
