use crate::client::{ClientError, Dash7Client};
use shoplitics_protocol::alp::DirectiveId;
use shoplitics_protocol::frame::MpipeFrame;
use std::collections::HashMap;
use tokio::time::Duration;

/// Radio session parameters matching the C++ BasicCommunication defaults.
#[derive(Debug, Clone)]
pub struct SessionParams {
    pub channel_id: u8,
    pub subnet: u8,
    pub subnet_mask: u8,
    pub frame_control_flags: u8,
    pub frame_control_flag_mask: u8,
    pub session_timeout: u16,
    pub dialog_response_timeout: u16,
    pub synctrain_length: u16,
    pub dlls_header: Vec<u8>,
}

impl Default for SessionParams {
    fn default() -> Self {
        Self {
            channel_id: 0x1E,
            subnet: 0xFF,
            subnet_mask: 0xFF,
            frame_control_flags: 0x00,
            frame_control_flag_mask: 0x00,
            session_timeout: 220,
            dialog_response_timeout: 200,
            synctrain_length: 100,
            dlls_header: vec![0x00],
        }
    }
}

/// Tag discovered during inventory.
#[derive(Debug, Clone)]
pub struct DiscoveredTag {
    pub uid: Vec<u8>,
    pub rssi: i8,
}

/// Result of an ISFB read operation.
#[derive(Debug, Clone)]
pub struct ReadResult {
    pub tag_uid: Vec<u8>,
    pub rssi: i8,
    pub file_id: u8,
    pub offset: u16,
    pub data: Vec<u8>,
}

/// Result of an ISFB write operation.
#[derive(Debug, Clone)]
pub struct WriteResult {
    pub tag_uid: Vec<u8>,
    pub rssi: i8,
    pub file_id: u8,
    pub error_code: u8,
}

/// Result of a shell command.
#[derive(Debug, Clone)]
pub struct ShellCommandResult {
    pub tag_uid: Vec<u8>,
    pub rssi: i8,
    pub source_port: u8,
    pub dest_port: u8,
    pub data: Vec<u8>,
}

/// System directive command constants.
const CMD_NEW_SESSION: u8 = 0x02;
const CMD_OPEN_REQUEST: u8 = 0x03;
const CMD_CLOSE_REQUEST: u8 = 0x04;
const CMD_START_FLOOD: u8 = 0x05;
const CMD_START_DIALOG: u8 = 0x06;

/// Addressing byte for open request.
const ADDRESSING_UNICAST: u8 = 0x00;
const ADDRESSING_BROADCAST: u8 = 0x40;

/// Communication layer that builds DASH-7 protocol sequences.
///
/// Each operation follows the session protocol:
/// NewSession -> OpenRequest -> Commands -> StartFlood/Dialog -> CloseRequest
pub struct Communication {
    client: Dash7Client,
    params: SessionParams,
    client_response_timeout: Duration,
}

impl Communication {
    /// Create a new Communication layer.
    pub fn new(client: Dash7Client, params: SessionParams) -> Self {
        let timeout = client.comm_timeout();
        Self {
            client,
            params,
            client_response_timeout: timeout,
        }
    }

    /// Non-blocking poll for controller-bound messages (logger events, AoF).
    /// Delegates to the underlying `Dash7Client`.
    pub async fn poll_controller_message(&self) -> Option<crate::client::ReceivedMessage> {
        self.client.controller_messages().await
    }

    /// Broadcast inventory: discover tags within radio range.
    ///
    /// Sends a flood-based query and collects responses for the given duration.
    /// Returns a list of discovered tags with UIDs and RSSI values.
    pub async fn inventory(
        &self,
        flood: bool,
        timeout_duration: Duration,
    ) -> Result<Vec<DiscoveredTag>, ClientError> {
        let frames = self.build_inventory_sequence(flood);
        for frame in &frames {
            self.client.send_no_response(frame.clone()).await?;
        }

        // Collect responses for the timeout duration.
        let mut tags: HashMap<Vec<u8>, i8> = HashMap::new();
        let deadline = tokio::time::Instant::now() + timeout_duration;

        loop {
            let remaining = deadline.saturating_duration_since(tokio::time::Instant::now());
            if remaining.is_zero() {
                break;
            }

            match self
                .client
                .send_and_receive(
                    // Send a no-op frame to trigger response collection.
                    // In practice, responses arrive asynchronously after the flood.
                    MpipeFrame::new(0, 0, false, vec![]),
                    remaining,
                )
                .await
            {
                Ok(frame) => {
                    if let Some(tag) = parse_inventory_response(&frame) {
                        tags.insert(tag.uid.clone(), tag.rssi);
                    }
                }
                Err(ClientError::Timeout) => break,
                Err(e) => return Err(e),
            }
        }

        Ok(tags
            .into_iter()
            .map(|(uid, rssi)| DiscoveredTag { uid, rssi })
            .collect())
    }

    /// Unicast ISFB read: read file data from a specific tag.
    pub async fn read_file(
        &self,
        tag_uid: u64,
        file_id: u8,
        file_block: u8,
        offset: u16,
        length: u16,
    ) -> Result<ReadResult, ClientError> {
        let frames = self.build_read_sequence(tag_uid, file_id, file_block, offset, length);

        // Send all protocol frames.
        for frame in &frames[..frames.len() - 1] {
            self.client.send_no_response(frame.clone()).await?;
        }

        // Send last frame and wait for response.
        let response = self
            .client
            .send_and_receive(
                frames.last().unwrap().clone(),
                self.client_response_timeout,
            )
            .await?;

        parse_read_response(&response)
    }

    /// Unicast ISFB write: write file data to a specific tag.
    pub async fn write_file(
        &self,
        tag_uid: u64,
        file_id: u8,
        file_block: u8,
        offset: u16,
        data: &[u8],
    ) -> Result<WriteResult, ClientError> {
        let frames = self.build_write_sequence(tag_uid, file_id, file_block, offset, data);

        for frame in &frames[..frames.len() - 1] {
            self.client.send_no_response(frame.clone()).await?;
        }

        let response = self
            .client
            .send_and_receive(
                frames.last().unwrap().clone(),
                self.client_response_timeout,
            )
            .await?;

        parse_write_response(&response)
    }

    /// Unicast shell command to a specific tag (or broadcast if flood=true).
    pub async fn shell_command(
        &self,
        tag_uid: u64,
        source_port: u8,
        dest_port: u8,
        data: &[u8],
        flood: bool,
    ) -> Result<ShellCommandResult, ClientError> {
        let frames =
            self.build_shell_command_sequence(tag_uid, source_port, dest_port, data, flood);

        for frame in &frames[..frames.len() - 1] {
            self.client.send_no_response(frame.clone()).await?;
        }

        let response = self
            .client
            .send_and_receive(
                frames.last().unwrap().clone(),
                self.client_response_timeout,
            )
            .await?;

        parse_shell_response(&response)
    }

    // --- Frame sequence builders ---

    fn build_new_session_frame(&self) -> MpipeFrame {
        let mut payload = Vec::with_capacity(7 + self.params.dlls_header.len());
        payload.push(self.params.channel_id);
        payload.push(self.params.subnet);
        payload.push(self.params.subnet_mask);
        payload.push(self.params.frame_control_flags);
        payload.push(self.params.frame_control_flag_mask);
        payload.extend_from_slice(&self.params.session_timeout.to_be_bytes());
        payload.extend_from_slice(&self.params.dlls_header);
        build_frame(DirectiveId::System as u8, CMD_NEW_SESSION, true, payload)
    }

    fn build_open_request_unicast(&self, tag_uid: u64) -> MpipeFrame {
        let mut payload = Vec::with_capacity(10);
        payload.push(ADDRESSING_UNICAST);
        payload.push(8); // UID length
        payload.extend_from_slice(&tag_uid.to_be_bytes());
        build_frame(
            DirectiveId::System as u8,
            CMD_OPEN_REQUEST,
            true,
            payload,
        )
    }

    fn build_open_request_broadcast(&self) -> MpipeFrame {
        let payload = vec![ADDRESSING_BROADCAST];
        build_frame(
            DirectiveId::System as u8,
            CMD_OPEN_REQUEST,
            true,
            payload,
        )
    }

    fn build_close_request_frame(&self) -> MpipeFrame {
        build_frame(DirectiveId::System as u8, CMD_CLOSE_REQUEST, false, vec![])
    }

    fn build_start_flood_frame(&self) -> MpipeFrame {
        let payload = self.params.synctrain_length.to_be_bytes().to_vec();
        build_frame(DirectiveId::System as u8, CMD_START_FLOOD, true, payload)
    }

    fn build_start_dialog_frame(&self) -> MpipeFrame {
        build_frame(DirectiveId::System as u8, CMD_START_DIALOG, true, vec![])
    }

    fn build_inventory_sequence(&self, flood: bool) -> Vec<MpipeFrame> {
        let mut frames = Vec::new();
        frames.push(self.build_new_session_frame());
        frames.push(self.build_open_request_broadcast());

        // PutCommand: A2pInitialRequest, InvFromFile, cmd_ext=0
        let put_cmd_payload = vec![0x40, 0x02, 0x00];
        frames.push(build_frame(
            DirectiveId::Query as u8,
            0x01, // PutCommand
            true,
            put_cmd_payload,
        ));

        // PutDialog: response timeout + channel list
        let mut dialog_payload = Vec::new();
        dialog_payload.extend_from_slice(&self.params.dialog_response_timeout.to_be_bytes());
        dialog_payload.push(0x00); // no response channel list
        frames.push(build_frame(
            DirectiveId::Query as u8,
            0x02, // PutDialog
            true,
            dialog_payload,
        ));

        if flood {
            frames.push(self.build_start_flood_frame());
        } else {
            frames.push(self.build_start_dialog_frame());
        }

        frames.push(self.build_close_request_frame());
        frames
    }

    fn build_read_sequence(
        &self,
        tag_uid: u64,
        file_id: u8,
        file_block: u8,
        offset: u16,
        length: u16,
    ) -> Vec<MpipeFrame> {
        let mut frames = Vec::new();
        frames.push(self.build_new_session_frame());
        frames.push(self.build_open_request_unicast(tag_uid));

        // ISFB ReadData command: file_block | 0x04 (ReadData nibble)
        let cmd = file_block | 0x04;
        let mut payload = Vec::with_capacity(5);
        payload.push(file_id);
        payload.extend_from_slice(&offset.to_be_bytes());
        payload.extend_from_slice(&length.to_be_bytes());
        frames.push(build_frame(DirectiveId::FileSystem as u8, cmd, true, payload));

        frames.push(self.build_start_dialog_frame());
        frames.push(self.build_close_request_frame());
        frames
    }

    fn build_write_sequence(
        &self,
        tag_uid: u64,
        file_id: u8,
        file_block: u8,
        offset: u16,
        data: &[u8],
    ) -> Vec<MpipeFrame> {
        let mut frames = Vec::new();
        frames.push(self.build_new_session_frame());
        frames.push(self.build_open_request_unicast(tag_uid));

        // ISFB WriteData command: file_block | 0x07 (WriteData nibble)
        let cmd = file_block | 0x07;
        let mut payload = Vec::with_capacity(5 + data.len());
        payload.push(file_id);
        payload.extend_from_slice(&offset.to_be_bytes());
        payload.extend_from_slice(&(data.len() as u16).to_be_bytes());
        payload.extend_from_slice(data);
        frames.push(build_frame(DirectiveId::FileSystem as u8, cmd, true, payload));

        frames.push(self.build_start_dialog_frame());
        frames.push(self.build_close_request_frame());
        frames
    }

    fn build_shell_command_sequence(
        &self,
        tag_uid: u64,
        source_port: u8,
        dest_port: u8,
        data: &[u8],
        flood: bool,
    ) -> Vec<MpipeFrame> {
        let mut frames = Vec::new();
        frames.push(self.build_new_session_frame());

        if flood {
            frames.push(self.build_open_request_broadcast());
        } else {
            frames.push(self.build_open_request_unicast(tag_uid));
        }

        // PutCommand: A2pInitialRequest (0x40), ApplicationShell (0x0F), cmd_ext=0
        let put_cmd_payload = vec![0x40, 0x0F, 0x00];
        frames.push(build_frame(
            DirectiveId::Query as u8,
            0x01,
            true,
            put_cmd_payload,
        ));

        // PutShell
        let mut shell_payload = Vec::with_capacity(3 + data.len());
        shell_payload.push(source_port);
        shell_payload.push(dest_port);
        shell_payload.push(data.len() as u8);
        shell_payload.extend_from_slice(data);
        frames.push(build_frame(
            DirectiveId::Query as u8,
            0x0B, // PutShell
            true,
            shell_payload,
        ));

        if flood {
            frames.push(self.build_start_flood_frame());
        } else {
            frames.push(self.build_start_dialog_frame());
        }

        frames.push(self.build_close_request_frame());
        frames
    }
}

/// Build an MpipeFrame from ALP message components.
fn build_frame(directive_id: u8, directive_cmd: u8, respond: bool, payload: Vec<u8>) -> MpipeFrame {
    MpipeFrame::new(directive_id, directive_cmd, respond, payload)
}

/// Parse an inventory response frame to extract tag UID and RSSI.
fn parse_inventory_response(frame: &MpipeFrame) -> Option<DiscoveredTag> {
    if frame.directive_id != DirectiveId::Response as u8 {
        return None;
    }
    if frame.command() != 0x05 {
        // Not an inventory response
        return None;
    }
    let payload = &frame.payload;
    if payload.is_empty() {
        return None;
    }
    let vid_used = payload[0] & 0x01 != 0;
    let (id_len, rssi_offset) = if vid_used { (2, 3) } else { (8, 9) };
    if payload.len() < rssi_offset + 1 {
        return None;
    }
    let uid = payload[1..1 + id_len].to_vec();
    let rssi = payload[rssi_offset] as i8;
    Some(DiscoveredTag { uid, rssi })
}

/// Parse a read response from an ISFB ReturnData frame.
fn parse_read_response(frame: &MpipeFrame) -> Result<ReadResult, ClientError> {
    if frame.directive_id != DirectiveId::Response as u8 {
        return Err(ClientError::Protocol(format!(
            "unexpected directive_id: {:#04x}",
            frame.directive_id
        )));
    }

    let payload = &frame.payload;
    if payload.is_empty() {
        return Err(ClientError::Protocol("empty response payload".into()));
    }

    let vid_used = payload[0] & 0x01 != 0;
    let (id_len, rssi_offset) = if vid_used { (2, 3) } else { (8, 9) };
    if payload.len() < rssi_offset + 1 {
        return Err(ClientError::Protocol("response too short for header".into()));
    }

    let tag_uid = payload[1..1 + id_len].to_vec();
    let rssi = payload[rssi_offset] as i8;
    let data_start = rssi_offset + 1;

    // Parse ISF query return: file_id, offset, length, data
    if payload.len() < data_start + 3 {
        return Err(ClientError::Protocol("response too short for file data".into()));
    }

    let file_id = payload[data_start];
    let offset = payload[data_start + 1] as u16;
    let length = payload[data_start + 2] as usize;
    let data = if payload.len() >= data_start + 3 + length {
        payload[data_start + 3..data_start + 3 + length].to_vec()
    } else {
        payload[data_start + 3..].to_vec()
    };

    Ok(ReadResult {
        tag_uid,
        rssi,
        file_id,
        offset,
        data,
    })
}

/// Parse a write response (typically a system response with error code).
fn parse_write_response(frame: &MpipeFrame) -> Result<WriteResult, ClientError> {
    let payload = &frame.payload;
    if payload.is_empty() {
        return Err(ClientError::Protocol("empty write response".into()));
    }

    let vid_used = payload[0] & 0x01 != 0;
    let (id_len, rssi_offset) = if vid_used { (2, 3) } else { (8, 9) };
    if payload.len() < rssi_offset + 1 {
        return Err(ClientError::Protocol("write response too short".into()));
    }

    let tag_uid = payload[1..1 + id_len].to_vec();
    let rssi = payload[rssi_offset] as i8;
    let data_start = rssi_offset + 1;

    // File error entry: file_id + error_code
    let file_id = if payload.len() > data_start {
        payload[data_start]
    } else {
        0
    };
    let error_code = if payload.len() > data_start + 1 {
        payload[data_start + 1]
    } else {
        0
    };

    Ok(WriteResult {
        tag_uid,
        rssi,
        file_id,
        error_code,
    })
}

/// Parse a shell command response.
fn parse_shell_response(frame: &MpipeFrame) -> Result<ShellCommandResult, ClientError> {
    let payload = &frame.payload;
    if payload.is_empty() {
        return Err(ClientError::Protocol("empty shell response".into()));
    }

    let vid_used = payload[0] & 0x01 != 0;
    let (id_len, rssi_offset) = if vid_used { (2, 3) } else { (8, 9) };
    if payload.len() < rssi_offset + 1 {
        return Err(ClientError::Protocol("shell response too short".into()));
    }

    let tag_uid = payload[1..1 + id_len].to_vec();
    let rssi = payload[rssi_offset] as i8;
    let data_start = rssi_offset + 1;

    if payload.len() < data_start + 2 {
        return Err(ClientError::Protocol(
            "shell response too short for ports".into(),
        ));
    }

    let source_port = payload[data_start];
    let dest_port = payload[data_start + 1];
    let data = payload[data_start + 2..].to_vec();

    Ok(ShellCommandResult {
        tag_uid,
        rssi,
        source_port,
        dest_port,
        data,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use shoplitics_protocol::alp::DirectiveId;
    use shoplitics_protocol::messages::system::{OpenRequestData, SystemMessage};

    #[test]
    fn session_params_default() {
        let params = SessionParams::default();
        assert_eq!(params.channel_id, 0x1E);
        assert_eq!(params.subnet, 0xFF);
        assert_eq!(params.subnet_mask, 0xFF);
        assert_eq!(params.frame_control_flags, 0x00);
        assert_eq!(params.frame_control_flag_mask, 0x00);
        assert_eq!(params.session_timeout, 220);
        assert_eq!(params.dialog_response_timeout, 200);
        assert_eq!(params.synctrain_length, 100);
        assert_eq!(params.dlls_header, vec![0x00]);
    }

    #[test]
    fn build_new_session_frame() {
        let params = SessionParams::default();
        let comm = make_test_comm(params.clone());
        let frame = comm.build_new_session_frame();

        assert_eq!(frame.directive_id, DirectiveId::System as u8);
        assert_eq!(frame.command(), CMD_NEW_SESSION);
        assert!(frame.respond());

        // Parse the payload as a SystemMessage to verify correctness.
        let msg = SystemMessage::parse(frame.command(), &frame.payload).unwrap();
        match msg {
            SystemMessage::NewSession(data) => {
                assert_eq!(data.channel, params.channel_id);
                assert_eq!(data.subnet, params.subnet);
                assert_eq!(data.subnet_mask, params.subnet_mask);
                assert_eq!(data.frame_control_flags, params.frame_control_flags);
                assert_eq!(data.frame_control_flag_mask, params.frame_control_flag_mask);
                assert_eq!(data.timeout, params.session_timeout);
                assert_eq!(data.dlls_header, params.dlls_header);
            }
            other => panic!("expected NewSession, got {:?}", other),
        }
    }

    #[test]
    fn build_open_request_unicast() {
        let params = SessionParams::default();
        let comm = make_test_comm(params);
        let tag_uid: u64 = 0x0102030405060708;
        let frame = comm.build_open_request_unicast(tag_uid);

        assert_eq!(frame.directive_id, DirectiveId::System as u8);
        assert_eq!(frame.command(), CMD_OPEN_REQUEST);

        let msg = SystemMessage::parse(frame.command(), &frame.payload).unwrap();
        match msg {
            SystemMessage::OpenRequest(OpenRequestData::UnicastUid(uid)) => {
                assert_eq!(uid, tag_uid);
            }
            other => panic!("expected UnicastUid, got {:?}", other),
        }
    }

    #[test]
    fn build_open_request_broadcast() {
        let params = SessionParams::default();
        let comm = make_test_comm(params);
        let frame = comm.build_open_request_broadcast();

        assert_eq!(frame.directive_id, DirectiveId::System as u8);
        assert_eq!(frame.command(), CMD_OPEN_REQUEST);

        let msg = SystemMessage::parse(frame.command(), &frame.payload).unwrap();
        assert!(matches!(
            msg,
            SystemMessage::OpenRequest(OpenRequestData::Broadcast)
        ));
    }

    #[test]
    fn build_read_sequence_has_correct_frame_count() {
        let params = SessionParams::default();
        let comm = make_test_comm(params);
        let frames = comm.build_read_sequence(0x0102030405060708, 0x01, 0x30, 0, 32);

        // NewSession + OpenRequest + ReadData + StartDialog + CloseRequest = 5
        assert_eq!(frames.len(), 5);

        // Verify frame types.
        assert_eq!(frames[0].directive_id, DirectiveId::System as u8);
        assert_eq!(frames[0].command(), CMD_NEW_SESSION);

        assert_eq!(frames[1].directive_id, DirectiveId::System as u8);
        assert_eq!(frames[1].command(), CMD_OPEN_REQUEST);

        assert_eq!(frames[2].directive_id, DirectiveId::FileSystem as u8);

        assert_eq!(frames[3].directive_id, DirectiveId::System as u8);
        assert_eq!(frames[3].command(), CMD_START_DIALOG);

        assert_eq!(frames[4].directive_id, DirectiveId::System as u8);
        assert_eq!(frames[4].command(), CMD_CLOSE_REQUEST);
    }

    #[test]
    fn build_write_sequence_contains_data() {
        let params = SessionParams::default();
        let comm = make_test_comm(params);
        let data = vec![0xAA, 0xBB, 0xCC];
        let frames = comm.build_write_sequence(0x0102030405060708, 0x05, 0x30, 0x10, &data);

        // NewSession + OpenRequest + WriteData + StartDialog + CloseRequest = 5
        assert_eq!(frames.len(), 5);

        // The write frame payload should contain file_id, offset, length, data.
        let write_frame = &frames[2];
        assert_eq!(write_frame.directive_id, DirectiveId::FileSystem as u8);
        // file_block=0x30, WriteData nibble=0x07 => cmd = 0x37
        assert_eq!(write_frame.command(), 0x37);
        // Payload: file_id(1) + offset(2) + length(2) + data(3) = 8
        assert_eq!(write_frame.payload.len(), 8);
        assert_eq!(write_frame.payload[0], 0x05); // file_id
        assert_eq!(&write_frame.payload[5..8], &data[..]); // actual data
    }

    #[test]
    fn parse_inventory_response_uid() {
        // Build a response frame with UID-based header.
        let mut payload = Vec::new();
        payload.push(0x00); // vid_used=false
        payload.extend_from_slice(&[0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08]); // UID
        payload.push(0xBA_u8); // rssi (-70 as i8 cast to u8)
        let frame = MpipeFrame::new(DirectiveId::Response as u8, 0x05, false, payload);

        let tag = parse_inventory_response(&frame).expect("should parse");
        assert_eq!(
            tag.uid,
            vec![0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08]
        );
        assert_eq!(tag.rssi, 0xBA_u8 as i8);
    }

    /// Create a Communication with a dummy client for testing frame builders.
    fn make_test_comm(params: SessionParams) -> Communication {
        use crate::client::Dash7Client;
        use tokio::sync::mpsc;

        let (frame_tx, _frame_rx) = mpsc::channel(1);
        let (_resp_tx, resp_rx) = mpsc::channel(1);
        let (_ctrl_tx, ctrl_rx) = mpsc::channel(1);
        let client = Dash7Client::new(
            frame_tx,
            resp_rx,
            ctrl_rx,
            Duration::from_millis(2000),
        );
        Communication::new(client, params)
    }
}
