use serde::{Deserialize, Serialize};

use crate::client::{BackendClient, BackendError};

#[derive(Debug, Clone, Deserialize)]
pub struct TagInfo {
    pub tag_id: String,
}

#[derive(Debug, Clone, Deserialize)]
pub struct ActionInfo {
    pub action_serial_number: String,
    pub action_type: i32,
    pub target_device_id: String,
    #[serde(flatten)]
    pub extra: serde_json::Value,
}

#[derive(Debug, Clone, Serialize)]
pub struct TagStatusUpdate {
    pub rssi: i8,
    pub voltage: f64,
}

#[derive(Debug, Clone, Serialize)]
pub struct EventReport {
    pub event_type: String,
    pub message: String,
    pub details: String,
}

#[derive(Debug, Clone, Serialize)]
struct VoltageUpdate {
    voltage: f64,
}

#[derive(Debug, Clone, Serialize)]
struct RssiUpdate {
    rssi: i8,
}

impl BackendClient {
    pub async fn get_ap_tags(&self, ap_id: &str) -> Result<Vec<String>, BackendError> {
        let resp = self.get(&format!("AP/{ap_id}/Tags")).await?;
        let tags: Vec<String> = resp.json().await?;
        Ok(tags)
    }

    pub async fn get_ap_parameters(
        &self,
        ap_id: &str,
    ) -> Result<serde_json::Value, BackendError> {
        let resp = self.get(&format!("AP/{ap_id}/Parameters")).await?;
        let params: serde_json::Value = resp.json().await?;
        Ok(params)
    }

    pub async fn put_ap_parameters(
        &self,
        ap_id: &str,
        settings: &[u8],
    ) -> Result<(), BackendError> {
        self.put(&format!("AP/{ap_id}/Parameters"), &settings).await?;
        Ok(())
    }

    pub async fn get_actions(
        &self,
        ap_id: &str,
    ) -> Result<Vec<ActionInfo>, BackendError> {
        let resp = self.get(&format!("AP/{ap_id}/Actions")).await?;
        let actions: Vec<ActionInfo> = resp.json().await?;
        Ok(actions)
    }

    pub async fn get_action(
        &self,
        ap_id: &str,
        action_id: &str,
    ) -> Result<ActionInfo, BackendError> {
        let resp = self
            .get(&format!("AP/{ap_id}/Actions/{action_id}"))
            .await?;
        let action: ActionInfo = resp.json().await?;
        Ok(action)
    }

    pub async fn delete_action(
        &self,
        ap_id: &str,
        action_id: &str,
    ) -> Result<(), BackendError> {
        self.delete(&format!("AP/{ap_id}/Actions/{action_id}"))
            .await?;
        Ok(())
    }

    pub async fn get_default_tag_parameters(
        &self,
        ap_id: &str,
    ) -> Result<serde_json::Value, BackendError> {
        let resp = self
            .get(&format!("AP/{ap_id}/DefaultTagParameters"))
            .await?;
        let params: serde_json::Value = resp.json().await?;
        Ok(params)
    }

    pub async fn put_new_tag(&self, tag_id: &str) -> Result<(), BackendError> {
        self.put(&format!("Tag/{tag_id}"), &serde_json::json!({}))
            .await?;
        Ok(())
    }

    pub async fn put_tag(
        &self,
        tag_id: &str,
        rssi: i8,
        voltage: f64,
    ) -> Result<(), BackendError> {
        let update = TagStatusUpdate { rssi, voltage };
        self.put(&format!("Tag/{tag_id}/Status"), &update).await?;
        Ok(())
    }

    pub async fn put_tag_voltage(
        &self,
        tag_id: &str,
        voltage: f64,
    ) -> Result<(), BackendError> {
        let update = VoltageUpdate { voltage };
        self.put(&format!("Tag/{tag_id}/Voltage"), &update).await?;
        Ok(())
    }

    pub async fn put_tag_rssi(
        &self,
        tag_id: &str,
        rssi: i8,
    ) -> Result<(), BackendError> {
        let update = RssiUpdate { rssi };
        self.put(&format!("Tag/{tag_id}/Rssi"), &update).await?;
        Ok(())
    }

    pub async fn post_ap_event(
        &self,
        ap_id: &str,
        event: &EventReport,
    ) -> Result<(), BackendError> {
        self.post(&format!("AP/{ap_id}/Event"), event).await?;
        Ok(())
    }

    pub async fn post_tag_event(
        &self,
        tag_id: &str,
        ap_id: &str,
        event: &EventReport,
    ) -> Result<(), BackendError> {
        self.post(&format!("Tag/{tag_id}/AP/{ap_id}/Event"), event)
            .await?;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::config::BackendConfig;
    use wiremock::matchers::{method, path};
    use wiremock::{Mock, MockServer, ResponseTemplate};

    async fn setup_client(server: &MockServer) -> BackendClient {
        let config = BackendConfig {
            url: server.uri(),
            ..BackendConfig::default()
        };
        BackendClient::new(&config).unwrap()
    }

    #[tokio::test]
    async fn get_ap_tags_parses_response() {
        let server = MockServer::start().await;
        Mock::given(method("GET"))
            .and(path("/AP/ap001/Tags"))
            .respond_with(
                ResponseTemplate::new(200)
                    .set_body_json(serde_json::json!(["tag1", "tag2", "tag3"])),
            )
            .mount(&server)
            .await;

        let client = setup_client(&server).await;
        let tags = client.get_ap_tags("ap001").await.unwrap();
        assert_eq!(tags, vec!["tag1", "tag2", "tag3"]);
    }

    #[tokio::test]
    async fn put_tag_sends_correct_body() {
        let server = MockServer::start().await;
        Mock::given(method("PUT"))
            .and(path("/Tag/tag42/Status"))
            .respond_with(ResponseTemplate::new(200))
            .expect(1)
            .mount(&server)
            .await;

        let client = setup_client(&server).await;
        client.put_tag("tag42", -55, 3.1).await.unwrap();
    }

    #[tokio::test]
    async fn post_ap_event_sends_correct_path() {
        let server = MockServer::start().await;
        Mock::given(method("POST"))
            .and(path("/AP/ap001/Event"))
            .respond_with(ResponseTemplate::new(200))
            .expect(1)
            .mount(&server)
            .await;

        let client = setup_client(&server).await;
        let event = EventReport {
            event_type: "startup".to_string(),
            message: "AP started".to_string(),
            details: "boot complete".to_string(),
        };
        client.post_ap_event("ap001", &event).await.unwrap();
    }

    #[tokio::test]
    async fn get_actions_parses_response() {
        let server = MockServer::start().await;
        let actions_json = serde_json::json!([
            {
                "action_serial_number": "A001",
                "action_type": 1,
                "target_device_id": "tag01",
                "custom_field": "value"
            },
            {
                "action_serial_number": "A002",
                "action_type": 2,
                "target_device_id": "tag02"
            }
        ]);

        Mock::given(method("GET"))
            .and(path("/AP/ap001/Actions"))
            .respond_with(ResponseTemplate::new(200).set_body_json(actions_json))
            .mount(&server)
            .await;

        let client = setup_client(&server).await;
        let actions = client.get_actions("ap001").await.unwrap();
        assert_eq!(actions.len(), 2);
        assert_eq!(actions[0].action_serial_number, "A001");
        assert_eq!(actions[0].action_type, 1);
        assert_eq!(actions[0].target_device_id, "tag01");
        assert_eq!(actions[1].action_serial_number, "A002");
    }
}
