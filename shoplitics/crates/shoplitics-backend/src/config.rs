use serde::Deserialize;

#[derive(Debug, Clone, Deserialize)]
pub struct BackendConfig {
    pub url: String,
    pub oauth: Option<OAuthConfig>,
    #[serde(default = "default_max_concurrent_requests")]
    pub max_concurrent_requests: usize,
    #[serde(default = "default_request_timeout_secs")]
    pub request_timeout_secs: u64,
}

#[derive(Debug, Clone, Deserialize)]
pub struct OAuthConfig {
    pub enabled: bool,
    pub token_url: String,
    pub client_id: String,
    pub client_secret: Option<String>,
}

fn default_max_concurrent_requests() -> usize {
    5
}

fn default_request_timeout_secs() -> u64 {
    20
}

impl Default for BackendConfig {
    fn default() -> Self {
        Self {
            url: "http://core.agaidi.com:81/APRestService.svc".to_string(),
            oauth: None,
            max_concurrent_requests: 5,
            request_timeout_secs: 20,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn backend_config_default() {
        let config = BackendConfig::default();
        assert_eq!(config.url, "http://core.agaidi.com:81/APRestService.svc");
        assert!(config.oauth.is_none());
        assert_eq!(config.max_concurrent_requests, 5);
        assert_eq!(config.request_timeout_secs, 20);
    }
}
