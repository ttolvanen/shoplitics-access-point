use crate::client::{route_messages, Dash7Client, ReceivedMessage};
use crate::codec::MpipeCodec;
use crate::comm::{Communication, SessionParams};
use futures::{SinkExt, StreamExt};
use shoplitics_protocol::frame::MpipeFrame;
use tokio::sync::mpsc;
use tokio::task::JoinHandle;
use tokio::time::Duration;
use tokio_serial::SerialPortBuilderExt;
use tokio_util::codec::Framed;

/// Serial port configuration.
#[derive(Debug, Clone, serde::Deserialize)]
pub struct SerialConfig {
    pub port: String,
    pub baud_rate: u32,
}

impl Default for SerialConfig {
    fn default() -> Self {
        Self {
            port: "/dev/ttySP1".to_string(),
            baud_rate: 921_600,
        }
    }
}

/// Errors from serial connection setup.
#[derive(Debug, thiserror::Error)]
pub enum SerialError {
    #[error("IO error: {0}")]
    Io(#[from] std::io::Error),
    #[error("serial error: {0}")]
    Serial(String),
}

/// A ready-to-use serial connection to the DASH-7 access point.
///
/// Owns the background tasks for reading, writing, and routing
/// frames over the serial port. All DASH-7 operations are accessed
/// through the `Communication` layer via [`comm()`](Self::comm).
pub struct SerialConnection {
    comm: Communication,
    router_handle: JoinHandle<()>,
    reader_handle: JoinHandle<()>,
    writer_handle: JoinHandle<()>,
}

impl SerialConnection {
    /// Open a serial connection with the given configuration.
    ///
    /// Spawns three background tasks:
    /// - **writer**: forwards outgoing frames to the serial port
    /// - **reader**: reads incoming frames from the serial port
    /// - **router**: classifies frames and dispatches to response or controller channels
    pub fn open(config: &SerialConfig) -> Result<Self, SerialError> {
        let port = tokio_serial::new(&config.port, config.baud_rate)
            .open_native_async()
            .map_err(|e| SerialError::Serial(e.to_string()))?;

        let framed = Framed::new(port, MpipeCodec::new());
        let (mut sink, mut stream) = framed.split();

        // Outgoing frames: client sends here, writer task forwards to serial.
        let (frame_to_serial_tx, mut frame_to_serial_rx) =
            mpsc::channel::<MpipeFrame>(32);

        // Incoming frames: reader task sends here, router consumes.
        let (frame_from_serial_tx, frame_from_serial_rx) =
            mpsc::channel::<MpipeFrame>(64);

        // Routed responses for the active operation.
        let (response_tx, response_rx) = mpsc::channel::<MpipeFrame>(16);

        // Routed controller messages (logger events, AoF).
        let (controller_tx, controller_rx) =
            mpsc::channel::<ReceivedMessage>(64);

        // Writer task: forward outgoing frames to the serial sink.
        let writer_handle = tokio::spawn(async move {
            while let Some(frame) = frame_to_serial_rx.recv().await {
                if let Err(e) = sink.send(frame).await {
                    tracing::error!("serial write error: {}", e);
                    break;
                }
            }
            tracing::debug!("serial writer task exiting");
        });

        // Reader task: read frames from serial and forward to router.
        let reader_handle = tokio::spawn(async move {
            while let Some(result) = stream.next().await {
                match result {
                    Ok(frame) => {
                        if frame_from_serial_tx.send(frame).await.is_err() {
                            break;
                        }
                    }
                    Err(e) => {
                        tracing::error!("serial read error: {}", e);
                        break;
                    }
                }
            }
            tracing::debug!("serial reader task exiting");
        });

        // Router task: classify incoming frames and dispatch to
        // response or controller channels.
        let router_handle = tokio::spawn(route_messages(
            frame_from_serial_rx,
            response_tx,
            controller_tx,
        ));

        let client = Dash7Client::new(
            frame_to_serial_tx,
            response_rx,
            controller_rx,
            Duration::from_millis(2000),
        );

        let comm = Communication::new(client, SessionParams::default());

        Ok(Self {
            comm,
            router_handle,
            reader_handle,
            writer_handle,
        })
    }

    /// Access the communication layer for DASH-7 operations
    /// (inventory, read/write files, shell commands).
    pub fn comm(&self) -> &Communication {
        &self.comm
    }

    /// Mutable access to the communication layer.
    /// Needed for updating session parameters at runtime.
    pub fn comm_mut(&mut self) -> &mut Communication {
        &mut self.comm
    }

    /// Abort all background tasks and shut down the connection.
    pub fn shutdown(self) {
        self.writer_handle.abort();
        self.reader_handle.abort();
        self.router_handle.abort();
    }
}
