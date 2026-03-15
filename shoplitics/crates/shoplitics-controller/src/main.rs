use std::time::Duration;

use clap::Parser;
use shoplitics_backend::client::BackendClient;
use shoplitics_controller::config::AppConfig;
use shoplitics_controller::manager::{ActionInput, TagManager};
use shoplitics_transport::serial::SerialConnection;

#[derive(Parser)]
#[command(name = "shoplitics-controller", about = "Shoplitics DASH-7 access point controller")]
struct Cli {
    /// Path to configuration file
    #[arg(short, long, default_value = "config/controller.toml")]
    config: String,
}

#[tokio::main]
async fn main() -> Result<(), Box<dyn std::error::Error>> {
    tracing_subscriber::fmt::init();

    let cli = Cli::parse();

    // Load config from TOML file
    let config_str = std::fs::read_to_string(&cli.config)?;
    let app_config: AppConfig = toml::from_str(&config_str)?;

    // Open serial connection
    let serial = SerialConnection::open(&app_config.serial)?;
    tracing::info!("Serial port opened: {}", app_config.serial.port);

    // Create backend client
    let backend = BackendClient::new(&app_config.backend)?;

    // Create tag manager
    let mut manager = TagManager::new(app_config.controller.clone());

    tracing::info!(ap_id = %app_config.controller.ap_id, "Controller starting main loop");

    loop {
        // 1. Poll backend if due
        if manager.should_poll_backend() {
            // Fetch tag list from backend
            match backend.get_ap_tags(&app_config.controller.ap_id).await {
                Ok(tags) => {
                    manager.sync_tags(&tags);
                    tracing::info!(count = manager.tag_count(), "Synced tags from backend");
                }
                Err(e) => tracing::warn!("Backend tag poll failed: {}", e),
            }

            // Fetch and distribute actions
            match backend.get_actions(&app_config.controller.ap_id).await {
                Ok(actions) => {
                    let inputs: Vec<ActionInput> = actions
                        .iter()
                        .map(|a| ActionInput {
                            action_serial_number: a.action_serial_number.clone(),
                            action_type: a.action_type as u8,
                            target_device_id: a.target_device_id.clone(),
                            file_id: a.extra.get("file_id").and_then(|v| v.as_u64()).map(|v| v as u8),
                            file_data: a
                                .extra
                                .get("file_data")
                                .and_then(|v| v.as_array())
                                .map(|arr| arr.iter().filter_map(|v| v.as_u64().map(|n| n as u8)).collect()),
                        })
                        .collect();
                    let added = manager.distribute_actions(&inputs);
                    if !added.is_empty() {
                        tracing::info!(count = added.len(), "Distributed actions to tags");
                    }
                }
                Err(e) => tracing::warn!("Backend action poll failed: {}", e),
            }

            manager.mark_backend_polled();
        }

        // 2. Check voltage timeouts
        let timed_out = manager.check_voltage_timeouts();
        if !timed_out.is_empty() {
            tracing::debug!(count = timed_out.len(), "Tags need voltage query");
        }

        // 3. Process controller messages (logger events, AoF)
        let comm = serial.comm();
        while let Some(msg) = comm.poll_controller_message().await {
            match msg {
                shoplitics_transport::client::ReceivedMessage::AnnouncementOfFile(alp) => {
                    // TODO: Parse AoF payload to extract tag_id, rssi, voltage
                    // and call manager.update_tag_voltage()
                    tracing::debug!("Received AoF message: {:?}", alp);
                }
                shoplitics_transport::client::ReceivedMessage::LoggerEvent(alp) => {
                    // TODO: Forward logger events to backend via post_ap_event
                    tracing::debug!("Received logger event: {:?}", alp);
                }
                shoplitics_transport::client::ReceivedMessage::Response(_) => {
                    // Unexpected on controller channel; ignore
                }
            }
        }

        // 4. Execute next action if no active target
        if !manager.has_active_target() {
            if let Some(tag_id) = manager.next_tag_with_actions() {
                let tag_id = tag_id.to_string();
                tracing::debug!(tag = %tag_id, "Targeting tag for action execution");

                // TODO: Get the next action from the tag, execute it via comm
                // (read_file / write_file / shell_command), handle the result,
                // report outcome to backend via delete_action on success,
                // and retry or fail on error.

                // For now, release the target so the loop can continue
                manager.release_current_target();
            }
        }

        // Small sleep to prevent busy loop
        tokio::time::sleep(Duration::from_millis(100)).await;
    }
}
