use serde::Deserialize;

/// Top-level application configuration loaded from a TOML file.
/// Aggregates serial, backend, and controller settings.
#[derive(Debug, Clone, Deserialize)]
pub struct AppConfig {
    pub serial: shoplitics_transport::serial::SerialConfig,
    pub backend: shoplitics_backend::config::BackendConfig,
    pub controller: ControllerConfig,
}

#[derive(Debug, Clone, Deserialize)]
pub struct ControllerConfig {
    pub ap_id: String,
    /// Seconds without contact before issuing a voltage query (C++ default: 200)
    pub voltage_query_timeout_secs: u64,
    /// Milliseconds before an action times out (C++ default: 5000)
    pub action_timeout_ms: u64,
    /// Maximum retries before marking an action as failed (C++ default: 5)
    pub max_action_retries: u8,
    /// Seconds between backend polling cycles (C++ default: 30)
    pub backend_poll_interval_secs: u64,
}

impl Default for ControllerConfig {
    fn default() -> Self {
        Self {
            ap_id: String::new(),
            voltage_query_timeout_secs: 200,
            action_timeout_ms: 5000,
            max_action_retries: 5,
            backend_poll_interval_secs: 30,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn default_config_values() {
        let config = ControllerConfig::default();
        assert_eq!(config.voltage_query_timeout_secs, 200);
        assert_eq!(config.action_timeout_ms, 5000);
        assert_eq!(config.max_action_retries, 5);
        assert_eq!(config.backend_poll_interval_secs, 30);
        assert!(config.ap_id.is_empty());
    }
}
