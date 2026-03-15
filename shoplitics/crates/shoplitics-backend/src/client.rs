use reqwest::Client;
use serde::Serialize;
use std::sync::Arc;
use std::time::{Duration, Instant};
use tokio::sync::{RwLock, Semaphore};
use tracing::{debug, warn};

use crate::config::{BackendConfig, OAuthConfig};

#[derive(Debug, thiserror::Error)]
pub enum BackendError {
    #[error("HTTP error: {0}")]
    Http(#[from] reqwest::Error),
    #[error("OAuth token fetch failed: {0}")]
    OAuthFailed(String),
    #[error("request timeout")]
    Timeout,
    #[error("server error: {status} {body}")]
    ServerError { status: u16, body: String },
    #[error("too many concurrent requests")]
    TooManyRequests,
    #[error("JSON error: {0}")]
    Json(#[from] serde_json::Error),
}

struct TokenState {
    token: String,
    expires_at: Instant,
}

pub struct BackendClient {
    client: Client,
    base_url: String,
    oauth_config: Option<OAuthConfig>,
    token_state: Arc<RwLock<Option<TokenState>>>,
    semaphore: Arc<Semaphore>,
    request_timeout: Duration,
}

impl BackendClient {
    pub fn new(config: &BackendConfig) -> Result<Self, BackendError> {
        let client = Client::builder()
            .timeout(Duration::from_secs(config.request_timeout_secs))
            .build()?;

        Ok(Self {
            client,
            base_url: config.url.trim_end_matches('/').to_string(),
            oauth_config: config.oauth.clone(),
            token_state: Arc::new(RwLock::new(None)),
            semaphore: Arc::new(Semaphore::new(config.max_concurrent_requests)),
            request_timeout: Duration::from_secs(config.request_timeout_secs),
        })
    }

    async fn ensure_token(&self) -> Result<Option<String>, BackendError> {
        let oauth_config = match &self.oauth_config {
            Some(c) if c.enabled => c,
            _ => return Ok(None),
        };

        // Check if existing token is still valid
        {
            let state = self.token_state.read().await;
            if let Some(ref ts) = *state {
                if ts.expires_at > Instant::now() + Duration::from_secs(30) {
                    return Ok(Some(ts.token.clone()));
                }
            }
        }

        // Fetch new token
        debug!("Fetching new OAuth token");
        let mut params = vec![
            ("grant_type", "client_credentials".to_string()),
            ("client_id", oauth_config.client_id.clone()),
        ];
        if let Some(ref secret) = oauth_config.client_secret {
            params.push(("client_secret", secret.clone()));
        }

        let resp = self
            .client
            .post(&oauth_config.token_url)
            .form(&params)
            .send()
            .await
            .map_err(|e| BackendError::OAuthFailed(e.to_string()))?;

        if !resp.status().is_success() {
            let body = resp.text().await.unwrap_or_default();
            return Err(BackendError::OAuthFailed(format!(
                "token endpoint returned error: {body}"
            )));
        }

        let json: serde_json::Value = resp
            .json()
            .await
            .map_err(|e| BackendError::OAuthFailed(e.to_string()))?;

        let token = json["access_token"]
            .as_str()
            .ok_or_else(|| BackendError::OAuthFailed("missing access_token".to_string()))?
            .to_string();

        let expires_in = json["expires_in"].as_u64().unwrap_or(3600);
        let expires_at = Instant::now() + Duration::from_secs(expires_in);

        {
            let mut state = self.token_state.write().await;
            *state = Some(TokenState { token: token.clone(), expires_at });
        }

        Ok(Some(token))
    }

    async fn acquire_permit(
        &self,
    ) -> Result<tokio::sync::OwnedSemaphorePermit, BackendError> {
        let semaphore = self.semaphore.clone();
        match tokio::time::timeout(self.request_timeout, semaphore.acquire_owned()).await {
            Ok(Ok(permit)) => Ok(permit),
            Ok(Err(_)) => Err(BackendError::TooManyRequests),
            Err(_) => Err(BackendError::Timeout),
        }
    }

    fn url(&self, path: &str) -> String {
        format!("{}/{}", self.base_url, path.trim_start_matches('/'))
    }

    async fn apply_auth(
        &self,
        builder: reqwest::RequestBuilder,
    ) -> Result<reqwest::RequestBuilder, BackendError> {
        if let Some(token) = self.ensure_token().await? {
            Ok(builder.bearer_auth(token))
        } else {
            Ok(builder)
        }
    }

    async fn check_response(
        &self,
        resp: reqwest::Response,
    ) -> Result<reqwest::Response, BackendError> {
        let status = resp.status();
        if status.is_server_error() || status.is_client_error() {
            let status_code = status.as_u16();
            let body = resp.text().await.unwrap_or_default();
            warn!(status = status_code, body = %body, "Backend error response");
            return Err(BackendError::ServerError {
                status: status_code,
                body,
            });
        }
        Ok(resp)
    }

    pub async fn get(&self, path: &str) -> Result<reqwest::Response, BackendError> {
        let _permit = self.acquire_permit().await?;
        let builder = self.client.get(self.url(path));
        let builder = self.apply_auth(builder).await?;
        let resp = builder.send().await?;
        self.check_response(resp).await
    }

    pub async fn put(
        &self,
        path: &str,
        body: &impl Serialize,
    ) -> Result<reqwest::Response, BackendError> {
        let _permit = self.acquire_permit().await?;
        let builder = self.client.put(self.url(path)).json(body);
        let builder = self.apply_auth(builder).await?;
        let resp = builder.send().await?;
        self.check_response(resp).await
    }

    pub async fn post(
        &self,
        path: &str,
        body: &impl Serialize,
    ) -> Result<reqwest::Response, BackendError> {
        let _permit = self.acquire_permit().await?;
        let builder = self.client.post(self.url(path)).json(body);
        let builder = self.apply_auth(builder).await?;
        let resp = builder.send().await?;
        self.check_response(resp).await
    }

    pub async fn delete(&self, path: &str) -> Result<reqwest::Response, BackendError> {
        let _permit = self.acquire_permit().await?;
        let builder = self.client.delete(self.url(path));
        let builder = self.apply_auth(builder).await?;
        let resp = builder.send().await?;
        self.check_response(resp).await
    }

    #[cfg(test)]
    pub(crate) fn semaphore(&self) -> &Arc<Semaphore> {
        &self.semaphore
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::config::BackendConfig;

    #[test]
    fn backend_client_creates_with_defaults() {
        let config = BackendConfig::default();
        let client = BackendClient::new(&config).unwrap();
        assert_eq!(client.base_url, "http://core.agaidi.com:81/APRestService.svc");
        assert!(client.oauth_config.is_none());
    }

    #[test]
    fn semaphore_limits_concurrency() {
        let config = BackendConfig {
            max_concurrent_requests: 3,
            ..BackendConfig::default()
        };
        let client = BackendClient::new(&config).unwrap();
        assert_eq!(client.semaphore().available_permits(), 3);
    }
}
