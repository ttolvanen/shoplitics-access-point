use std::time::Duration;

pub const ACTION_TIMEOUT: Duration = Duration::from_millis(5000);
const MAX_FAIL_COUNT: u8 = 5;
const MAX_RADIO_FAIL_COUNT: u8 = 3;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActionType {
    GetApParameters,
    Isfb,
    ApFirmware,
    ResetBeacon,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActionOutcome {
    Success,
    Failed,
    RadioFailed,
    InProgress,
}

/// Represents an action to be executed on a tag or the AP itself
#[derive(Debug, Clone)]
pub struct Action {
    pub action_id: String,
    pub ap_id: String,
    pub target_id: String,
    pub action_type: ActionType,
    pub local: bool,
    pub broadcast: bool,
    outcome: ActionOutcome,
    fail_counter: u8,
    radio_fail_counter: u8,
    needs_synctrain: bool,
    pub timeout: Duration,
    pub data: ActionData,
}

#[derive(Debug, Clone)]
pub enum ActionData {
    Isfb {
        file_id: u8,
        file_data: Vec<u8>,
        isfb_action_type: u8, // 0=read, 1=write
    },
    ApFirmware {
        firmware_data: Vec<u8>,
        firmware_type: String,
    },
    ResetBeacon,
    GetApParameters,
}

impl Action {
    pub fn new_isfb(
        action_id: String,
        ap_id: String,
        target_id: String,
        file_id: u8,
        data: Vec<u8>,
        isfb_type: u8,
    ) -> Self {
        Self {
            action_id,
            ap_id,
            target_id,
            action_type: ActionType::Isfb,
            local: false,
            broadcast: false,
            outcome: ActionOutcome::InProgress,
            fail_counter: 0,
            radio_fail_counter: 0,
            needs_synctrain: false,
            timeout: ACTION_TIMEOUT,
            data: ActionData::Isfb {
                file_id,
                file_data: data,
                isfb_action_type: isfb_type,
            },
        }
    }

    /// Creates an ISFB read action for file 0x20 (voltage query)
    pub fn new_voltage_query(target_id: String) -> Self {
        Self::new_isfb(
            String::new(),
            String::new(),
            target_id,
            0x20,
            Vec::new(),
            0, // read
        )
    }

    pub fn is_done(&self) -> bool {
        matches!(self.outcome, ActionOutcome::Success | ActionOutcome::Failed)
    }

    pub fn outcome(&self) -> ActionOutcome {
        self.outcome
    }

    pub fn needs_synctrain(&self) -> bool {
        self.needs_synctrain
    }

    pub fn mark_success(&mut self) {
        self.outcome = ActionOutcome::Success;
    }

    /// Increments fail counter. Returns false if max exceeded.
    pub fn record_failure(&mut self) -> bool {
        self.fail_counter += 1;
        if self.fail_counter > MAX_FAIL_COUNT {
            self.outcome = ActionOutcome::Failed;
            return false;
        }
        true
    }

    /// Increments radio fail counter. Every 3rd increments main fail counter.
    /// On first fail or after 3, sets needs_synctrain. Returns false if max exceeded.
    pub fn record_radio_failure(&mut self) -> bool {
        self.radio_fail_counter += 1;

        if self.radio_fail_counter == 1 {
            self.needs_synctrain = true;
        }

        if self.radio_fail_counter >= MAX_RADIO_FAIL_COUNT {
            self.radio_fail_counter = 0;
            self.needs_synctrain = true;
            return self.record_failure();
        }

        true
    }

    pub fn reset_fail_counters(&mut self) {
        self.fail_counter = 0;
        self.radio_fail_counter = 0;
        self.needs_synctrain = false;
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn new_isfb_action() {
        let action = Action::new_isfb(
            "act-1".into(),
            "ap-1".into(),
            "tag-1".into(),
            0x10,
            vec![1, 2, 3],
            1,
        );
        assert_eq!(action.action_id, "act-1");
        assert_eq!(action.ap_id, "ap-1");
        assert_eq!(action.target_id, "tag-1");
        assert_eq!(action.action_type, ActionType::Isfb);
        assert_eq!(action.outcome(), ActionOutcome::InProgress);
        assert!(!action.is_done());
        match &action.data {
            ActionData::Isfb {
                file_id,
                file_data,
                isfb_action_type,
            } => {
                assert_eq!(*file_id, 0x10);
                assert_eq!(file_data, &[1, 2, 3]);
                assert_eq!(*isfb_action_type, 1);
            }
            _ => panic!("expected Isfb data"),
        }
    }

    #[test]
    fn voltage_query_creates_read_action() {
        let action = Action::new_voltage_query("tag-42".into());
        assert_eq!(action.target_id, "tag-42");
        assert_eq!(action.action_type, ActionType::Isfb);
        match &action.data {
            ActionData::Isfb {
                file_id,
                file_data,
                isfb_action_type,
            } => {
                assert_eq!(*file_id, 0x20);
                assert!(file_data.is_empty());
                assert_eq!(*isfb_action_type, 0); // read
            }
            _ => panic!("expected Isfb data"),
        }
    }

    #[test]
    fn fail_counter_max_exceeded() {
        let mut action = Action::new_voltage_query("tag-1".into());
        for _ in 0..MAX_FAIL_COUNT {
            assert!(action.record_failure());
        }
        // 6th call exceeds max
        assert!(!action.record_failure());
        assert_eq!(action.outcome(), ActionOutcome::Failed);
        assert!(action.is_done());
    }

    #[test]
    fn radio_fail_increments_main_every_third() {
        let mut action = Action::new_voltage_query("tag-1".into());
        // 3 radio fails should cause 1 main fail
        assert!(action.record_radio_failure()); // radio=1, main=0
        assert!(action.record_radio_failure()); // radio=2, main=0
        assert!(action.record_radio_failure()); // radio=3→0, main=1

        // Do this 5 times total (15 radio fails) to hit max_fail_count=5
        for _ in 0..4 {
            assert!(action.record_radio_failure());
            assert!(action.record_radio_failure());
            assert!(action.record_radio_failure());
        }
        // main fail counter is now 5, next set of 3 radio fails will exceed
        assert!(action.record_radio_failure());
        assert!(action.record_radio_failure());
        assert!(!action.record_radio_failure()); // main=6, exceeds max
    }

    #[test]
    fn radio_fail_sets_synctrain() {
        let mut action = Action::new_voltage_query("tag-1".into());
        assert!(!action.needs_synctrain());
        action.record_radio_failure(); // first radio fail
        assert!(action.needs_synctrain());
    }

    #[test]
    fn mark_success_sets_outcome() {
        let mut action = Action::new_voltage_query("tag-1".into());
        assert_eq!(action.outcome(), ActionOutcome::InProgress);
        action.mark_success();
        assert_eq!(action.outcome(), ActionOutcome::Success);
        assert!(action.is_done());
    }
}
