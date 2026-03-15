use shoplitics_protocol::alp::{AlpMessage, DirectiveId};
use shoplitics_protocol::frame::MpipeFrame;
use std::sync::Arc;
use tokio::sync::{mpsc, Mutex};
use tokio::time::Duration;

/// Errors from the DASH7 client.
#[derive(Debug, thiserror::Error)]
pub enum ClientError {
    #[error("communication timeout")]
    Timeout,
    #[error("MPipe not open")]
    NotOpen,
    #[error("MPipe busy (reserved by another operation)")]
    Busy,
    #[error("send failed: {0}")]
    SendFailed(String),
    #[error("protocol error: {0}")]
    Protocol(String),
    #[error("IO error: {0}")]
    Io(#[from] std::io::Error),
    #[error("max retries exceeded")]
    MaxRetriesExceeded,
}

/// A received message with routing info.
#[derive(Debug, Clone)]
pub enum ReceivedMessage {
    /// Logger/event messages — always forwarded to controller.
    LoggerEvent(AlpMessage),
    /// Announcement of file — always forwarded to controller.
    AnnouncementOfFile(AlpMessage),
    /// Response to the active operation.
    Response(MpipeFrame),
}

/// Command byte for AnnouncementOfFile responses.
const CMD_ANNOUNCEMENT_OF_FILE: u8 = 0x07;

/// The DASH7 client manages serial communication with the CC430.
///
/// It handles:
/// - MPipe reservation (only one operation at a time)
/// - Sending frames and receiving responses
/// - Communication timeouts
/// - Message routing (logger/AoF vs response)
pub struct Dash7Client {
    /// Channel to send frames to the serial writer task.
    frame_tx: mpsc::Sender<MpipeFrame>,
    /// Reservation lock — only one operation at a time.
    reservation: Arc<Mutex<()>>,
    /// Channel for receiving response frames (active operation).
    response_rx: Arc<Mutex<mpsc::Receiver<MpipeFrame>>>,
    /// Channel for controller-bound messages (logger, AoF).
    controller_rx: Arc<Mutex<mpsc::Receiver<ReceivedMessage>>>,
    /// Default communication timeout.
    comm_timeout: Duration,
    /// Consecutive timeout counter for auto-reset.
    timeout_count: Arc<Mutex<u32>>,
    /// Max consecutive timeouts before reset.
    max_timeouts: u32,
}

impl Dash7Client {
    /// Create a new DASH7 client.
    ///
    /// - `frame_tx`: channel to send outgoing frames to the serial writer task.
    /// - `response_rx`: channel receiving routed response frames.
    /// - `controller_rx`: channel receiving routed controller messages (logger, AoF).
    /// - `comm_timeout`: default timeout waiting for a response.
    pub fn new(
        frame_tx: mpsc::Sender<MpipeFrame>,
        response_rx: mpsc::Receiver<MpipeFrame>,
        controller_rx: mpsc::Receiver<ReceivedMessage>,
        comm_timeout: Duration,
    ) -> Self {
        Self {
            frame_tx,
            reservation: Arc::new(Mutex::new(())),
            response_rx: Arc::new(Mutex::new(response_rx)),
            controller_rx: Arc::new(Mutex::new(controller_rx)),
            comm_timeout,
            timeout_count: Arc::new(Mutex::new(0)),
            max_timeouts: 10,
        }
    }

    /// Send a frame and wait for a response within the given timeout.
    ///
    /// Acquires the reservation lock so only one operation uses MPipe at a time.
    /// On timeout, increments the consecutive timeout counter.
    pub async fn send_and_receive(
        &self,
        frame: MpipeFrame,
        timeout_duration: Duration,
    ) -> Result<MpipeFrame, ClientError> {
        let _guard = self.reservation.lock().await;

        self.frame_tx
            .send(frame)
            .await
            .map_err(|e| ClientError::SendFailed(e.to_string()))?;

        let result = {
            let mut rx = self.response_rx.lock().await;
            tokio::time::timeout(timeout_duration, rx.recv()).await
        };

        match result {
            Ok(Some(response)) => {
                // Reset timeout counter on successful response.
                let mut count = self.timeout_count.lock().await;
                *count = 0;
                Ok(response)
            }
            Ok(None) => Err(ClientError::NotOpen),
            Err(_) => {
                let mut count = self.timeout_count.lock().await;
                *count += 1;
                if *count >= self.max_timeouts {
                    *count = 0;
                    Err(ClientError::MaxRetriesExceeded)
                } else {
                    Err(ClientError::Timeout)
                }
            }
        }
    }

    /// Send a frame without waiting for a response.
    pub async fn send_no_response(&self, frame: MpipeFrame) -> Result<(), ClientError> {
        self.frame_tx
            .send(frame)
            .await
            .map_err(|e| ClientError::SendFailed(e.to_string()))
    }

    /// Non-blocking poll for controller-bound messages (logger events, AoF).
    pub async fn controller_messages(&self) -> Option<ReceivedMessage> {
        let mut rx = self.controller_rx.lock().await;
        rx.try_recv().ok()
    }

    /// Returns the default communication timeout.
    pub fn comm_timeout(&self) -> Duration {
        self.comm_timeout
    }
}

/// Routes incoming frames to the appropriate channel.
///
/// Logger messages go to `controller_tx`. AnnouncementOfFile response messages
/// go to `controller_tx`. Everything else goes to `response_tx`.
pub async fn route_messages(
    mut frame_rx: mpsc::Receiver<MpipeFrame>,
    response_tx: mpsc::Sender<MpipeFrame>,
    controller_tx: mpsc::Sender<ReceivedMessage>,
) {
    while let Some(frame) = frame_rx.recv().await {
        let dir_id = DirectiveId::try_from(frame.directive_id);
        match dir_id {
            Ok(DirectiveId::Logger) => {
                if let Ok(msg) = AlpMessage::parse(
                    frame.directive_id,
                    frame.directive_cmd,
                    &frame.payload,
                ) {
                    let _ = controller_tx
                        .send(ReceivedMessage::LoggerEvent(msg))
                        .await;
                }
            }
            Ok(DirectiveId::Response) if frame.command() == CMD_ANNOUNCEMENT_OF_FILE => {
                if let Ok(msg) = AlpMessage::parse(
                    frame.directive_id,
                    frame.directive_cmd,
                    &frame.payload,
                ) {
                    let _ = controller_tx
                        .send(ReceivedMessage::AnnouncementOfFile(msg))
                        .await;
                }
            }
            _ => {
                let _ = response_tx.send(frame).await;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use shoplitics_protocol::frame::MpipeFrame;

    /// Build a Logger frame with a minimal ApEvent payload.
    fn make_logger_frame() -> MpipeFrame {
        // Logger directive_id = 0x04, cmd 0x04 (ApEvent)
        // Payload: event_type(1) + event_code(4) + msg_len(1) = 6 bytes minimum
        let payload = vec![0x01, 0x00, 0x00, 0x12, 0x34, 0x00];
        MpipeFrame::new(DirectiveId::Logger as u8, 0x04, false, payload)
    }

    /// Build an AnnouncementOfFile response frame.
    fn make_aof_frame() -> MpipeFrame {
        // Response directive_id = 0x83, cmd 0x07 (AnnouncementOfFile)
        // Payload: flags(1) + sender_id(2 for vid) + rssi(1) + file_id(1) + offset(1) + length(1) + data
        let payload = vec![
            0x01, // vid_used=true
            0x12, 0x34, // sender_id (VID)
            0xCE, // rssi (-50 as u8)
            0x01, // file_id
            0x00, // offset
            0x01, // length
            0xAA, // data
        ];
        MpipeFrame::new(DirectiveId::Response as u8, CMD_ANNOUNCEMENT_OF_FILE, false, payload)
    }

    /// Build a regular response frame (not AoF).
    fn make_regular_response_frame() -> MpipeFrame {
        // Response directive_id = 0x83, cmd 0x05 (Inventory)
        let payload = vec![
            0x00, // vid_used=false
            0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, // uid
            0xBA, // rssi
        ];
        MpipeFrame::new(DirectiveId::Response as u8, 0x05, false, payload)
    }

    #[tokio::test]
    async fn route_logger_to_controller() {
        let (frame_tx, frame_rx) = mpsc::channel(16);
        let (response_tx, mut response_rx) = mpsc::channel(16);
        let (controller_tx, mut controller_rx) = mpsc::channel(64);

        tokio::spawn(route_messages(frame_rx, response_tx, controller_tx));

        frame_tx.send(make_logger_frame()).await.unwrap();

        let msg = tokio::time::timeout(Duration::from_millis(100), controller_rx.recv())
            .await
            .expect("timed out")
            .expect("channel closed");

        assert!(matches!(msg, ReceivedMessage::LoggerEvent(_)));

        // Should NOT appear on response channel.
        assert!(response_rx.try_recv().is_err());
    }

    #[tokio::test]
    async fn route_aof_to_controller() {
        let (frame_tx, frame_rx) = mpsc::channel(16);
        let (response_tx, mut response_rx) = mpsc::channel(16);
        let (controller_tx, mut controller_rx) = mpsc::channel(64);

        tokio::spawn(route_messages(frame_rx, response_tx, controller_tx));

        frame_tx.send(make_aof_frame()).await.unwrap();

        let msg = tokio::time::timeout(Duration::from_millis(100), controller_rx.recv())
            .await
            .expect("timed out")
            .expect("channel closed");

        assert!(matches!(msg, ReceivedMessage::AnnouncementOfFile(_)));

        // Should NOT appear on response channel.
        assert!(response_rx.try_recv().is_err());
    }

    #[tokio::test]
    async fn route_response_to_active() {
        let (frame_tx, frame_rx) = mpsc::channel(16);
        let (response_tx, mut response_rx) = mpsc::channel(16);
        let (controller_tx, mut controller_rx) = mpsc::channel(64);

        tokio::spawn(route_messages(frame_rx, response_tx, controller_tx));

        let sent = make_regular_response_frame();
        frame_tx.send(sent.clone()).await.unwrap();

        let received = tokio::time::timeout(Duration::from_millis(100), response_rx.recv())
            .await
            .expect("timed out")
            .expect("channel closed");

        assert_eq!(received.directive_id, sent.directive_id);
        assert_eq!(received.payload, sent.payload);

        // Should NOT appear on controller channel.
        assert!(controller_rx.try_recv().is_err());
    }

    #[tokio::test]
    async fn send_and_receive_basic() {
        let (frame_tx, mut frame_rx) = mpsc::channel::<MpipeFrame>(32);
        let (response_tx, response_rx) = mpsc::channel::<MpipeFrame>(16);
        let (_controller_tx, controller_rx) = mpsc::channel::<ReceivedMessage>(64);

        let client = Dash7Client::new(
            frame_tx,
            response_rx,
            controller_rx,
            Duration::from_millis(2000),
        );

        let expected_response = MpipeFrame::new(0x83, 0x05, false, vec![0x01, 0x02]);

        // Spawn a task that reads the sent frame and injects a response.
        let resp_clone = expected_response.clone();
        tokio::spawn(async move {
            let _sent = frame_rx.recv().await.expect("no frame sent");
            response_tx.send(resp_clone).await.expect("send failed");
        });

        let outgoing = MpipeFrame::new(0x81, 0x02, true, vec![0xAA]);
        let result = client
            .send_and_receive(outgoing, Duration::from_millis(500))
            .await
            .expect("should succeed");

        assert_eq!(result.directive_id, expected_response.directive_id);
        assert_eq!(result.payload, expected_response.payload);
    }

    #[tokio::test]
    async fn send_and_receive_timeout() {
        let (frame_tx, _frame_rx) = mpsc::channel::<MpipeFrame>(32);
        let (_response_tx, response_rx) = mpsc::channel::<MpipeFrame>(16);
        let (_controller_tx, controller_rx) = mpsc::channel::<ReceivedMessage>(64);

        let client = Dash7Client::new(
            frame_tx,
            response_rx,
            controller_rx,
            Duration::from_millis(50),
        );

        let outgoing = MpipeFrame::new(0x81, 0x02, true, vec![]);
        let result = client
            .send_and_receive(outgoing, Duration::from_millis(50))
            .await;

        assert!(matches!(result, Err(ClientError::Timeout)));
    }
}
