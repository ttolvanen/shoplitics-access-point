use std::collections::{BTreeMap, VecDeque};
use std::time::Instant;

use crate::action::Action;

/// Represents a DASH-7 tag in the AP's area
#[derive(Debug)]
pub struct Tag {
    uid: String,
    voltage_base: f32,
    action_queue: BTreeMap<String, Action>,
    priority_queue: VecDeque<Action>,
    current_action: Option<Action>,
    last_contact: Option<Instant>,
}

impl Tag {
    pub fn new(uid: String) -> Self {
        Self {
            uid,
            voltage_base: 0.0,
            action_queue: BTreeMap::new(),
            priority_queue: VecDeque::new(),
            current_action: None,
            last_contact: None,
        }
    }

    pub fn uid(&self) -> &str {
        &self.uid
    }

    pub fn voltage_base(&self) -> f32 {
        self.voltage_base
    }

    pub fn set_voltage_base(&mut self, voltage: f32) {
        self.voltage_base = voltage;
    }

    /// Adds action to the queue. Returns true if added, false if duplicate action_id.
    pub fn add_action(&mut self, action: Action) -> bool {
        if self.action_queue.contains_key(&action.action_id) {
            return false;
        }
        self.action_queue.insert(action.action_id.clone(), action);
        true
    }

    /// Adds action to the front of the priority queue. Returns true.
    pub fn add_priority_action(&mut self, action: Action) -> bool {
        self.priority_queue.push_front(action);
        true
    }

    /// True if any undone actions exist in either queue.
    pub fn has_pending_actions(&self) -> bool {
        !self.priority_queue.is_empty()
            || self.action_queue.values().any(|a| !a.is_done())
    }

    pub fn has_action(&self, action_id: &str) -> bool {
        self.action_queue.contains_key(action_id)
    }

    /// Returns the next action to execute. Priority queue first, then action_queue.
    /// Sets the returned action as current_action.
    pub fn next_action(&mut self) -> Option<&mut Action> {
        if let Some(action) = self.priority_queue.pop_front() {
            self.current_action = Some(action);
        } else {
            // Find first undone action from the sorted action_queue
            let next_id = self
                .action_queue
                .iter()
                .find(|(_, a)| !a.is_done())
                .map(|(id, _)| id.clone());

            if let Some(id) = next_id {
                let action = self.action_queue.remove(&id).unwrap();
                self.current_action = Some(action);
            } else {
                return None;
            }
        }
        self.current_action.as_mut()
    }

    /// Marks current action as success, returns its action_id.
    pub fn complete_current_action(&mut self) -> Option<String> {
        if let Some(ref mut action) = self.current_action {
            action.mark_success();
            let id = action.action_id.clone();
            // Move completed action back to queue for later removal
            let action = self.current_action.take().unwrap();
            self.action_queue.insert(id.clone(), action);
            Some(id)
        } else {
            None
        }
    }

    /// Records failure on current action. Returns (action_id, max_exceeded).
    pub fn fail_current_action(&mut self) -> Option<(String, bool)> {
        if let Some(ref mut action) = self.current_action {
            let ok = action.record_failure();
            let id = action.action_id.clone();
            let exceeded = !ok;
            // Move action back to queue
            let action = self.current_action.take().unwrap();
            self.action_queue.insert(id.clone(), action);
            Some((id, exceeded))
        } else {
            None
        }
    }

    /// Removes a completed action from the queue.
    pub fn remove_done_action(&mut self, action_id: &str) -> bool {
        if let Some(action) = self.action_queue.get(action_id) {
            if action.is_done() {
                self.action_queue.remove(action_id);
                return true;
            }
        }
        false
    }

    /// Updates last_contact to now.
    pub fn touch(&mut self) {
        self.last_contact = Some(Instant::now());
    }

    pub fn last_contact(&self) -> Option<Instant> {
        self.last_contact
    }

    /// Calculates voltage from raw sensor value.
    pub fn calculate_voltage(&self, raw_value: u8) -> f32 {
        self.voltage_base * raw_value as f32
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::action::Action;

    #[test]
    fn add_action_prevents_duplicates() {
        let mut tag = Tag::new("tag-1".into());
        let a1 = Action::new_isfb("act-1".into(), "ap".into(), "tag-1".into(), 0x10, vec![], 0);
        let a2 = Action::new_isfb("act-1".into(), "ap".into(), "tag-1".into(), 0x11, vec![], 1);
        assert!(tag.add_action(a1));
        assert!(!tag.add_action(a2));
    }

    #[test]
    fn priority_queue_runs_first() {
        let mut tag = Tag::new("tag-1".into());
        let normal = Action::new_isfb("act-normal".into(), "ap".into(), "tag-1".into(), 0x10, vec![], 0);
        let priority = Action::new_isfb("act-priority".into(), "ap".into(), "tag-1".into(), 0x20, vec![], 0);

        tag.add_action(normal);
        tag.add_priority_action(priority);

        let next = tag.next_action().unwrap();
        assert_eq!(next.action_id, "act-priority");
    }

    #[test]
    fn has_pending_actions_with_empty_queue() {
        let tag = Tag::new("tag-1".into());
        assert!(!tag.has_pending_actions());
    }

    #[test]
    fn calculate_voltage() {
        let mut tag = Tag::new("tag-1".into());
        tag.set_voltage_base(0.01);
        let v = tag.calculate_voltage(200);
        assert!((v - 2.0).abs() < f32::EPSILON);
    }

    #[test]
    fn complete_current_action_returns_id() {
        let mut tag = Tag::new("tag-1".into());
        let action = Action::new_isfb("act-1".into(), "ap".into(), "tag-1".into(), 0x10, vec![], 0);
        tag.add_action(action);
        tag.next_action();
        let id = tag.complete_current_action();
        assert_eq!(id, Some("act-1".to_string()));
    }

    #[test]
    fn touch_updates_last_contact() {
        let mut tag = Tag::new("tag-1".into());
        assert!(tag.last_contact().is_none());
        tag.touch();
        assert!(tag.last_contact().is_some());
    }
}
