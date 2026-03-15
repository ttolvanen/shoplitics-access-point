use crate::alp::{AlpError, FileBlock, FileError};

/// Commands within the FileSystem directive (ID 0x01).
/// The full directive_cmd byte is: file_block | command_nibble.
const CMD_READ_PERMS: u8 = 0x00;
const CMD_RETURN_PERMS: u8 = 0x01;
const CMD_WRITE_PERMS: u8 = 0x03;
const CMD_READ_DATA: u8 = 0x04;
const CMD_RETURN_DATA: u8 = 0x05;
const CMD_WRITE_DATA: u8 = 0x07;
const CMD_READ_HEADER: u8 = 0x08;
const CMD_RETURN_HEADER: u8 = 0x09;
const CMD_DELETE_FILE: u8 = 0x0A;
const CMD_CREATE_FILE: u8 = 0x0B;
const CMD_READ_HEADER_AND_DATA: u8 = 0x0C;
const CMD_RETURN_HEADER_AND_DATA: u8 = 0x0D;
const CMD_RESTORE_FILE: u8 = 0x0E;
const CMD_FILE_ERROR: u8 = 0x0F;

#[derive(Debug, Clone, PartialEq)]
pub struct ReadDataEntry {
    pub file_id: u8,
    pub offset: u16,
    pub length: u16,
}

#[derive(Debug, Clone, PartialEq)]
pub struct WriteDataEntry {
    pub file_id: u8,
    pub offset: u16,
    pub data: Vec<u8>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct PermissionEntry {
    pub file_id: u8,
    pub permissions: u8,
}

#[derive(Debug, Clone, PartialEq)]
pub struct FileHeaderEntry {
    pub file_id: u8,
    pub permissions: u8,
    pub length: u16,
    pub alloc: u16,
}

#[derive(Debug, Clone, PartialEq)]
pub struct ReturnHeaderAndDataEntry {
    pub file_id: u8,
    pub permissions: u8,
    pub length: u16,
    pub alloc: u16,
    pub offset: u16,
    pub data: Vec<u8>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct FileErrorEntry {
    pub file_id: u8,
    pub error_code: FileError,
}

#[derive(Debug, Clone, PartialEq)]
pub enum FileSystemMessage {
    ReadPermissions { file_block: FileBlock, file_ids: Vec<u8> },
    ReturnPermissions { file_block: FileBlock, entries: Vec<PermissionEntry> },
    WritePermissions { file_block: FileBlock, entries: Vec<PermissionEntry> },
    ReadData { file_block: FileBlock, entries: Vec<ReadDataEntry> },
    ReturnData { file_block: FileBlock, entries: Vec<WriteDataEntry> },
    WriteData { file_block: FileBlock, entries: Vec<WriteDataEntry> },
    ReadHeader { file_block: FileBlock, file_ids: Vec<u8> },
    ReturnHeader { file_block: FileBlock, entries: Vec<FileHeaderEntry> },
    DeleteFile { file_block: FileBlock, file_ids: Vec<u8> },
    CreateFile { file_block: FileBlock, entries: Vec<FileHeaderEntry> },
    ReadHeaderAndData { file_block: FileBlock, entries: Vec<ReadDataEntry> },
    ReturnHeaderAndData { file_block: FileBlock, entries: Vec<ReturnHeaderAndDataEntry> },
    RestoreFile { file_block: FileBlock, file_ids: Vec<u8> },
    FileError { file_block: FileBlock, entries: Vec<FileErrorEntry> },
}

fn parse_file_block(cmd: u8) -> Result<FileBlock, AlpError> {
    FileBlock::try_from(cmd & 0x70).map_err(|v| AlpError::UnknownCommand(v))
}

fn cmd_nibble(cmd: u8) -> u8 {
    cmd & 0x0F
}

impl FileSystemMessage {
    pub fn parse(cmd: u8, payload: &[u8]) -> Result<Self, AlpError> {
        let file_block = parse_file_block(cmd)?;
        let nibble = cmd_nibble(cmd);

        match nibble {
            n if n == CMD_READ_PERMS => {
                Ok(Self::ReadPermissions { file_block, file_ids: payload.to_vec() })
            }
            n if n == CMD_RETURN_PERMS || n == CMD_WRITE_PERMS => {
                let entries = parse_permission_entries(payload)?;
                if n == CMD_WRITE_PERMS {
                    Ok(Self::WritePermissions { file_block, entries })
                } else {
                    Ok(Self::ReturnPermissions { file_block, entries })
                }
            }
            n if n == CMD_READ_DATA || n == CMD_READ_HEADER_AND_DATA => {
                let entries = parse_read_data_entries(payload)?;
                if n == CMD_READ_DATA {
                    Ok(Self::ReadData { file_block, entries })
                } else {
                    Ok(Self::ReadHeaderAndData { file_block, entries })
                }
            }
            n if n == CMD_RETURN_DATA || n == CMD_WRITE_DATA => {
                let entries = parse_write_data_entries(payload)?;
                if n == CMD_WRITE_DATA {
                    Ok(Self::WriteData { file_block, entries })
                } else {
                    Ok(Self::ReturnData { file_block, entries })
                }
            }
            n if n == CMD_READ_HEADER => {
                Ok(Self::ReadHeader { file_block, file_ids: payload.to_vec() })
            }
            n if n == CMD_RETURN_HEADER || n == CMD_CREATE_FILE => {
                let entries = parse_file_header_entries(payload)?;
                if n == CMD_CREATE_FILE {
                    Ok(Self::CreateFile { file_block, entries })
                } else {
                    Ok(Self::ReturnHeader { file_block, entries })
                }
            }
            n if n == CMD_DELETE_FILE => {
                Ok(Self::DeleteFile { file_block, file_ids: payload.to_vec() })
            }
            n if n == CMD_RETURN_HEADER_AND_DATA => {
                let entries = parse_return_header_and_data_entries(payload)?;
                Ok(Self::ReturnHeaderAndData { file_block, entries })
            }
            n if n == CMD_RESTORE_FILE => {
                Ok(Self::RestoreFile { file_block, file_ids: payload.to_vec() })
            }
            n if n == CMD_FILE_ERROR => {
                let entries = parse_file_error_entries(payload)?;
                Ok(Self::FileError { file_block, entries })
            }
            other => Err(AlpError::UnknownCommand(other)),
        }
    }

    pub fn to_parts(&self) -> (u8, Vec<u8>) {
        match self {
            Self::ReadPermissions { file_block, file_ids } => {
                (*file_block as u8 | CMD_READ_PERMS, file_ids.clone())
            }
            Self::ReturnPermissions { file_block, entries } => {
                (*file_block as u8 | CMD_RETURN_PERMS, serialize_permission_entries(entries))
            }
            Self::WritePermissions { file_block, entries } => {
                (*file_block as u8 | CMD_WRITE_PERMS, serialize_permission_entries(entries))
            }
            Self::ReadData { file_block, entries } => {
                (*file_block as u8 | CMD_READ_DATA, serialize_read_data_entries(entries))
            }
            Self::ReturnData { file_block, entries } => {
                (*file_block as u8 | CMD_RETURN_DATA, serialize_write_data_entries(entries))
            }
            Self::WriteData { file_block, entries } => {
                (*file_block as u8 | CMD_WRITE_DATA, serialize_write_data_entries(entries))
            }
            Self::ReadHeader { file_block, file_ids } => {
                (*file_block as u8 | CMD_READ_HEADER, file_ids.clone())
            }
            Self::ReturnHeader { file_block, entries } => {
                (*file_block as u8 | CMD_RETURN_HEADER, serialize_file_header_entries(entries))
            }
            Self::DeleteFile { file_block, file_ids } => {
                (*file_block as u8 | CMD_DELETE_FILE, file_ids.clone())
            }
            Self::CreateFile { file_block, entries } => {
                (*file_block as u8 | CMD_CREATE_FILE, serialize_file_header_entries(entries))
            }
            Self::ReadHeaderAndData { file_block, entries } => {
                (*file_block as u8 | CMD_READ_HEADER_AND_DATA, serialize_read_data_entries(entries))
            }
            Self::ReturnHeaderAndData { file_block, entries } => {
                (*file_block as u8 | CMD_RETURN_HEADER_AND_DATA, serialize_return_header_and_data_entries(entries))
            }
            Self::RestoreFile { file_block, file_ids } => {
                (*file_block as u8 | CMD_RESTORE_FILE, file_ids.clone())
            }
            Self::FileError { file_block, entries } => {
                (*file_block as u8 | CMD_FILE_ERROR, serialize_file_error_entries(entries))
            }
        }
    }
}

fn parse_permission_entries(payload: &[u8]) -> Result<Vec<PermissionEntry>, AlpError> {
    if payload.len() % 2 != 0 {
        return Err(AlpError::PayloadTooShort { needed: payload.len() + 1, got: payload.len() });
    }
    Ok(payload.chunks_exact(2)
        .map(|c| PermissionEntry { file_id: c[0], permissions: c[1] })
        .collect())
}

fn serialize_permission_entries(entries: &[PermissionEntry]) -> Vec<u8> {
    let mut buf = Vec::with_capacity(entries.len() * 2);
    for e in entries {
        buf.push(e.file_id);
        buf.push(e.permissions);
    }
    buf
}

fn parse_read_data_entries(payload: &[u8]) -> Result<Vec<ReadDataEntry>, AlpError> {
    if payload.len() % 5 != 0 {
        return Err(AlpError::PayloadTooShort { needed: payload.len() + (5 - payload.len() % 5), got: payload.len() });
    }
    Ok(payload.chunks_exact(5)
        .map(|c| ReadDataEntry {
            file_id: c[0],
            offset: u16::from_be_bytes([c[1], c[2]]),
            length: u16::from_be_bytes([c[3], c[4]]),
        })
        .collect())
}

fn serialize_read_data_entries(entries: &[ReadDataEntry]) -> Vec<u8> {
    let mut buf = Vec::with_capacity(entries.len() * 5);
    for e in entries {
        buf.push(e.file_id);
        buf.extend_from_slice(&e.offset.to_be_bytes());
        buf.extend_from_slice(&e.length.to_be_bytes());
    }
    buf
}

fn parse_write_data_entries(payload: &[u8]) -> Result<Vec<WriteDataEntry>, AlpError> {
    let mut entries = Vec::new();
    let mut pos = 0;
    while pos < payload.len() {
        if pos + 5 > payload.len() {
            return Err(AlpError::PayloadTooShort { needed: pos + 5, got: payload.len() });
        }
        let file_id = payload[pos];
        let offset = u16::from_be_bytes([payload[pos + 1], payload[pos + 2]]);
        let length = u16::from_be_bytes([payload[pos + 3], payload[pos + 4]]) as usize;
        pos += 5;
        if pos + length > payload.len() {
            return Err(AlpError::PayloadTooShort { needed: pos + length, got: payload.len() });
        }
        let data = payload[pos..pos + length].to_vec();
        pos += length;
        entries.push(WriteDataEntry { file_id, offset, data });
    }
    Ok(entries)
}

fn serialize_write_data_entries(entries: &[WriteDataEntry]) -> Vec<u8> {
    let mut buf = Vec::new();
    for e in entries {
        buf.push(e.file_id);
        buf.extend_from_slice(&e.offset.to_be_bytes());
        buf.extend_from_slice(&(e.data.len() as u16).to_be_bytes());
        buf.extend_from_slice(&e.data);
    }
    buf
}

fn parse_file_header_entries(payload: &[u8]) -> Result<Vec<FileHeaderEntry>, AlpError> {
    if payload.len() % 6 != 0 {
        return Err(AlpError::PayloadTooShort { needed: payload.len() + (6 - payload.len() % 6), got: payload.len() });
    }
    Ok(payload.chunks_exact(6)
        .map(|c| FileHeaderEntry {
            file_id: c[0],
            permissions: c[1],
            length: u16::from_be_bytes([c[2], c[3]]),
            alloc: u16::from_be_bytes([c[4], c[5]]),
        })
        .collect())
}

fn serialize_file_header_entries(entries: &[FileHeaderEntry]) -> Vec<u8> {
    let mut buf = Vec::with_capacity(entries.len() * 6);
    for e in entries {
        buf.push(e.file_id);
        buf.push(e.permissions);
        buf.extend_from_slice(&e.length.to_be_bytes());
        buf.extend_from_slice(&e.alloc.to_be_bytes());
    }
    buf
}

fn parse_return_header_and_data_entries(payload: &[u8]) -> Result<Vec<ReturnHeaderAndDataEntry>, AlpError> {
    let mut entries = Vec::new();
    let mut pos = 0;
    while pos < payload.len() {
        if pos + 10 > payload.len() {
            return Err(AlpError::PayloadTooShort { needed: pos + 10, got: payload.len() });
        }
        let file_id = payload[pos];
        let permissions = payload[pos + 1];
        let length = u16::from_be_bytes([payload[pos + 2], payload[pos + 3]]);
        let alloc = u16::from_be_bytes([payload[pos + 4], payload[pos + 5]]);
        let offset = u16::from_be_bytes([payload[pos + 6], payload[pos + 7]]);
        let data_length = u16::from_be_bytes([payload[pos + 8], payload[pos + 9]]) as usize;
        pos += 10;
        if pos + data_length > payload.len() {
            return Err(AlpError::PayloadTooShort { needed: pos + data_length, got: payload.len() });
        }
        let data = payload[pos..pos + data_length].to_vec();
        pos += data_length;
        entries.push(ReturnHeaderAndDataEntry { file_id, permissions, length, alloc, offset, data });
    }
    Ok(entries)
}

fn serialize_return_header_and_data_entries(entries: &[ReturnHeaderAndDataEntry]) -> Vec<u8> {
    let mut buf = Vec::new();
    for e in entries {
        buf.push(e.file_id);
        buf.push(e.permissions);
        buf.extend_from_slice(&e.length.to_be_bytes());
        buf.extend_from_slice(&e.alloc.to_be_bytes());
        buf.extend_from_slice(&e.offset.to_be_bytes());
        buf.extend_from_slice(&(e.data.len() as u16).to_be_bytes());
        buf.extend_from_slice(&e.data);
    }
    buf
}

fn parse_file_error_entries(payload: &[u8]) -> Result<Vec<FileErrorEntry>, AlpError> {
    if payload.len() % 2 != 0 {
        return Err(AlpError::PayloadTooShort { needed: payload.len() + 1, got: payload.len() });
    }
    Ok(payload.chunks_exact(2)
        .map(|c| FileErrorEntry {
            file_id: c[0],
            error_code: FileError::try_from(c[1]).unwrap_or(FileError::Unknown),
        })
        .collect())
}

fn serialize_file_error_entries(entries: &[FileErrorEntry]) -> Vec<u8> {
    let mut buf = Vec::with_capacity(entries.len() * 2);
    for e in entries {
        buf.push(e.file_id);
        buf.push(e.error_code as u8);
    }
    buf
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn read_data_roundtrip() {
        let msg = FileSystemMessage::ReadData {
            file_block: FileBlock::Isfb,
            entries: vec![ReadDataEntry { file_id: 0x01, offset: 0x0010, length: 0x0020 }],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = FileSystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn write_data_roundtrip() {
        let msg = FileSystemMessage::WriteData {
            file_block: FileBlock::Isfsb,
            entries: vec![WriteDataEntry { file_id: 0x05, offset: 0x0000, data: vec![0xAA, 0xBB] }],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = FileSystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn create_file_roundtrip() {
        let msg = FileSystemMessage::CreateFile {
            file_block: FileBlock::Gfb,
            entries: vec![FileHeaderEntry { file_id: 0x01, permissions: 0xFF, length: 100, alloc: 200 }],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = FileSystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn return_header_and_data_roundtrip() {
        let msg = FileSystemMessage::ReturnHeaderAndData {
            file_block: FileBlock::Isfb,
            entries: vec![ReturnHeaderAndDataEntry {
                file_id: 0x01, permissions: 0xAA, length: 50, alloc: 100,
                offset: 0, data: vec![1, 2, 3, 4, 5],
            }],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = FileSystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn file_error_roundtrip() {
        let msg = FileSystemMessage::FileError {
            file_block: FileBlock::Isfb,
            entries: vec![FileErrorEntry { file_id: 0x01, error_code: FileError::NoPermission }],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = FileSystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }

    #[test]
    fn permission_entries_roundtrip() {
        let msg = FileSystemMessage::WritePermissions {
            file_block: FileBlock::Gfb,
            entries: vec![
                PermissionEntry { file_id: 0x01, permissions: 0xFF },
                PermissionEntry { file_id: 0x02, permissions: 0x0F },
            ],
        };
        let (cmd, payload) = msg.to_parts();
        let parsed = FileSystemMessage::parse(cmd, &payload).unwrap();
        assert_eq!(parsed, msg);
    }
}
