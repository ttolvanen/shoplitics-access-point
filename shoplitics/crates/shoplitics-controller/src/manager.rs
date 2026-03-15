use std::collections::{HashMap, HashSet, VecDeque};
use std::time::{Duration, Instant};

use crate::action::Action;
use crate::config::ControllerConfig;
use crate::tag::Tag;

/// Input from backend describing an action to distribute to a tag.
/// Defined locally to avoid circular dependency on shoplitics-backend.
#[derive(Debug, Clone)]
pub struct ActionInput {
    pub action_serial_number: String,
    pub action_type: u8,
    pub target_device_id: String,
    pub file_id: Option<u8>,
    pub file_data: Option<Vec<u8>>,
}

/// Orchestrates tag discovery, action execution, and backend sync.
///
/// The manager is synchronous — it acts as a state machine driven by
/// the async main loop, keeping orchestration logic decoupled from tokio.
pub struct TagManager {
    config: ControllerConfig,
    tags: HashMap<String, Tag>,
    /// Round-robin order of tag UIDs
    tag_order: VecDeque<String>,
    /// Currently executing tag (if any)
    current_target: Option<String>,
    /// Last time we polled backend for tags/actions
    last_backend_poll: Option<Instant>,
    /// Tracks last contact per tag for voltage timeout detection
    voltage_timeouts: HashMap<String, Instant>,
}

impl TagManager {
    pub fn new(config: ControllerConfig) -> Self {
        Self {
            config,
            tags: HashMap::new(),
            tag_order: VecDeque::new(),
            current_target: None,
            last_backend_poll: None,
            voltage_timeouts: HashMap::new(),
        }
    }

    /// Sync tags from backend. Creates new Tag objects, removes tags no longer present.
    pub fn sync_tags(&mut self, backend_tags: &[String]) {
        // Add new tags
        for tag_id in backend_tags {
            if !self.tags.contains_key(tag_id) {
                self.tags.insert(tag_id.clone(), Tag::new(tag_id.clone()));
                self.tag_order.push_back(tag_id.clone());
                self.voltage_timeouts.insert(tag_id.clone(), Instant::now());
            }
        }
        // Remove tags not in backend list
        let backend_set: HashSet<&String> = backend_tags.iter().collect();
        self.tags.retain(|k, _| backend_set.contains(k));
        self.tag_order.retain(|k| backend_set.contains(k));
        self.voltage_timeouts.retain(|k, _| backend_set.contains(k));
    }

    /// Distribute actions from backend to tags.
    /// Returns list of action IDs that were successfully added.
    pub fn distribute_actions(&mut self, actions: &[ActionInput]) -> Vec<String> {
        let mut added = Vec::new();
        for input in actions {
            // Only handle ISFB actions for now (action_type == 1)
            if input.action_type != 1 {
                continue;
            }
            if let Some(tag) = self.tags.get_mut(&input.target_device_id) {
                if tag.has_action(&input.action_serial_number) {
                    continue;
                }
                let action = Action::new_isfb(
                    input.action_serial_number.clone(),
                    self.config.ap_id.clone(),
                    input.target_device_id.clone(),
                    input.file_id.unwrap_or(0),
                    input.file_data.clone().unwrap_or_default(),
                    1, // write
                );
                if tag.add_action(action) {
                    added.push(input.action_serial_number.clone());
                }
            }
        }
        added
    }

    /// Get the next tag that has pending actions (round-robin).
    /// Sets it as current target and moves it to the back of the order.
    pub fn next_tag_with_actions(&mut self) -> Option<&str> {
        let len = self.tag_order.len();
        for i in 0..len {
            let tag_id = &self.tag_order[i];
            if let Some(tag) = self.tags.get(tag_id) {
                if tag.has_pending_actions() {
                    let tag_id = self.tag_order.remove(i).unwrap();
                    self.current_target = Some(tag_id.clone());
                    self.tag_order.push_back(tag_id);
                    return self.current_target.as_deref();
                }
            }
        }
        None
    }

    /// Release current target (called after action completes or fails).
    /// Moves the tag to the back of round-robin order.
    pub fn release_current_target(&mut self) {
        if let Some(target) = self.current_target.take() {
            if let Some(pos) = self.tag_order.iter().position(|t| t == &target) {
                let tag_id = self.tag_order.remove(pos).unwrap();
                self.tag_order.push_back(tag_id);
            }
        }
    }

    /// Check for voltage timeouts. Returns UIDs of tags that need voltage queries.
    /// Adds priority voltage query actions for timed-out tags.
    pub fn check_voltage_timeouts(&mut self) -> Vec<String> {
        let timeout = Duration::from_secs(self.config.voltage_query_timeout_secs);
        let mut timed_out = Vec::new();

        for (tag_id, last_seen) in &self.voltage_timeouts {
            if last_seen.elapsed() >= timeout {
                timed_out.push(tag_id.clone());
            }
        }

        for tag_id in &timed_out {
            if let Some(tag) = self.tags.get_mut(tag_id) {
                if !tag.has_pending_actions() {
                    let action = Action::new_voltage_query(tag_id.clone());
                    tag.add_priority_action(action);
                }
            }
        }

        timed_out
    }

    /// Record tag contact (resets voltage timeout timer).
    pub fn touch_tag(&mut self, tag_id: &str) {
        if let Some(tag) = self.tags.get_mut(tag_id) {
            tag.touch();
        }
        if let Some(timeout) = self.voltage_timeouts.get_mut(tag_id) {
            *timeout = Instant::now();
        }
    }

    /// Process a voltage update from AoF message.
    /// Resets tag contact timer and returns calculated voltage.
    pub fn update_tag_voltage(&mut self, tag_id: &str, _rssi: i8, raw_voltage: u8) -> Option<f32> {
        self.touch_tag(tag_id);
        self.tags.get(tag_id).map(|tag| tag.calculate_voltage(raw_voltage))
    }

    /// Check if backend polling is due.
    pub fn should_poll_backend(&self) -> bool {
        match self.last_backend_poll {
            None => true,
            Some(last) => last.elapsed() >= Duration::from_secs(self.config.backend_poll_interval_secs),
        }
    }

    /// Mark that backend was polled.
    pub fn mark_backend_polled(&mut self) {
        self.last_backend_poll = Some(Instant::now());
    }

    /// Get tag count.
    pub fn tag_count(&self) -> usize {
        self.tags.len()
    }

    /// Get a tag by UID (for action execution).
    pub fn get_tag_mut(&mut self, tag_id: &str) -> Option<&mut Tag> {
        self.tags.get_mut(tag_id)
    }

    /// Get current target UID.
    pub fn current_target(&self) -> Option<&str> {
        self.current_target.as_deref()
    }

    /// Check if there's an active target.
    pub fn has_active_target(&self) -> bool {
        self.current_target.is_some()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn test_config() -> ControllerConfig {
        ControllerConfig {
            ap_id: "ap-test".into(),
            ..ControllerConfig::default()
        }
    }

    fn make_action_input(serial: &str, target: &str) -> ActionInput {
        ActionInput {
            action_serial_number: serial.into(),
            action_type: 1,
            target_device_id: target.into(),
            file_id: Some(0x10),
            file_data: Some(vec![1, 2, 3]),
        }
    }

    #[test]
    fn sync_tags_adds_new() {
        let mut mgr = TagManager::new(test_config());
        mgr.sync_tags(&["tag1".into(), "tag2".into()]);
        assert_eq!(mgr.tag_count(), 2);
    }

    #[test]
    fn sync_tags_removes_missing() {
        let mut mgr = TagManager::new(test_config());
        mgr.sync_tags(&["tag1".into(), "tag2".into()]);
        assert_eq!(mgr.tag_count(), 2);
        mgr.sync_tags(&["tag1".into()]);
        assert_eq!(mgr.tag_count(), 1);
        assert!(mgr.get_tag_mut("tag1").is_some());
        assert!(mgr.get_tag_mut("tag2").is_none());
    }

    #[test]
    fn round_robin_ordering() {
        let mut mgr = TagManager::new(test_config());
        mgr.sync_tags(&["tag1".into(), "tag2".into(), "tag3".into()]);

        // Add actions to tag1 and tag3
        let a1 = Action::new_isfb("a1".into(), "ap".into(), "tag1".into(), 0x10, vec![], 1);
        let a3 = Action::new_isfb("a3".into(), "ap".into(), "tag3".into(), 0x10, vec![], 1);
        mgr.get_tag_mut("tag1").unwrap().add_action(a1);
        mgr.get_tag_mut("tag3").unwrap().add_action(a3);

        // First call should return tag1 (first in order with actions)
        let first = mgr.next_tag_with_actions().unwrap().to_string();
        assert_eq!(first, "tag1");

        // tag1 is now at the back; next should be tag3
        mgr.current_target = None; // simulate release without moving again
        let second = mgr.next_tag_with_actions().unwrap().to_string();
        assert_eq!(second, "tag3");
    }

    #[test]
    fn release_current_target_moves_to_back() {
        let mut mgr = TagManager::new(test_config());
        mgr.sync_tags(&["tag1".into(), "tag2".into(), "tag3".into()]);

        let action = Action::new_isfb("a1".into(), "ap".into(), "tag1".into(), 0x10, vec![], 1);
        mgr.get_tag_mut("tag1").unwrap().add_action(action);

        mgr.next_tag_with_actions();
        assert!(mgr.has_active_target());

        mgr.release_current_target();
        assert!(!mgr.has_active_target());

        // tag1 should be at the back of the order
        assert_eq!(mgr.tag_order.back().unwrap(), "tag1");
    }

    #[test]
    fn voltage_timeout_creates_priority_action() {
        let mut mgr = TagManager::new(ControllerConfig {
            voltage_query_timeout_secs: 0, // immediate timeout
            ..test_config()
        });
        mgr.sync_tags(&["tag1".into()]);

        // Force the timeout entry to be in the past
        std::thread::sleep(Duration::from_millis(10));

        let timed_out = mgr.check_voltage_timeouts();
        assert!(timed_out.contains(&"tag1".to_string()));

        // Tag should now have a pending priority action
        assert!(mgr.get_tag_mut("tag1").unwrap().has_pending_actions());
    }

    #[test]
    fn touch_tag_resets_timeout() {
        let mut mgr = TagManager::new(ControllerConfig {
            voltage_query_timeout_secs: 1,
            ..test_config()
        });
        mgr.sync_tags(&["tag1".into()]);
        mgr.touch_tag("tag1");

        // Should not timeout immediately after touch
        let timed_out = mgr.check_voltage_timeouts();
        assert!(!timed_out.contains(&"tag1".to_string()));
    }

    #[test]
    fn distribute_actions_skips_duplicates() {
        let mut mgr = TagManager::new(test_config());
        mgr.sync_tags(&["tag1".into()]);

        let input = make_action_input("act-1", "tag1");
        let added = mgr.distribute_actions(&[input.clone()]);
        assert_eq!(added.len(), 1);

        // Adding the same action again should be skipped
        let added = mgr.distribute_actions(&[input]);
        assert!(added.is_empty());
    }

    #[test]
    fn should_poll_backend_initially_true() {
        let mgr = TagManager::new(test_config());
        assert!(mgr.should_poll_backend());
    }

    #[test]
    fn update_tag_voltage_calculates_correctly() {
        let mut mgr = TagManager::new(test_config());
        mgr.sync_tags(&["tag1".into()]);
        mgr.get_tag_mut("tag1").unwrap().set_voltage_base(0.01);

        let voltage = mgr.update_tag_voltage("tag1", -50, 200);
        assert!(voltage.is_some());
        let v = voltage.unwrap();
        assert!((v - 2.0).abs() < f32::EPSILON);
    }
}
