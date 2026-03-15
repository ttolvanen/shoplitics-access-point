//! MPipe reset sequences for the CC430 microcontroller.
//!
//! Two reset mechanisms are supported:
//! - GPIO reset (production access points): toggles the hardware reset pin
//! - DTR reset (TagConfigurator / desktop): uses serial DTR control line

use crate::gpio::{GpioError, GpioPin};
use std::time::Duration;
use tokio::time::sleep;

/// Performs the MPipe reset sequence using GPIO.
///
/// This resets the CC430 microcontroller by:
/// 1. Setting the reset pin to output mode
/// 2. Pulling reset low (assert reset)
/// 3. Pulling reset high (release reset)
/// 4. Setting the pin back to input mode
///
/// Corresponds to the NEW_AP variant of `MPipe::reset()` in the C++ codebase.
pub async fn mpipe_reset_gpio(pin: &mut dyn GpioPin) -> Result<(), GpioError> {
    pin.set_output()?;
    sleep(Duration::from_millis(1)).await;

    pin.set_value(false)?;
    sleep(Duration::from_millis(1)).await;

    pin.set_value(true)?;

    pin.set_input()?;

    Ok(())
}

/// Trait for DTR-based reset (serial port control line).
///
/// Used on platforms without GPIO access (e.g., desktop with TagConfigurator).
pub trait DtrControl: Send {
    fn set_dtr(&mut self, value: bool) -> Result<(), std::io::Error>;
}

/// Performs the MPipe reset sequence using DTR signaling.
///
/// This is the fallback reset mechanism for non-GPIO platforms.
/// Corresponds to the non-NEW_AP variant of `MPipe::reset()` in the C++ codebase.
pub async fn mpipe_reset_dtr(dtr: &mut dyn DtrControl) -> Result<(), std::io::Error> {
    dtr.set_dtr(true)?;
    sleep(Duration::from_millis(2)).await;
    dtr.set_dtr(false)?;
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::gpio::{MockCall, MockPin};

    #[tokio::test]
    async fn gpio_reset_sequence() {
        let mut pin = MockPin::new();

        mpipe_reset_gpio(&mut pin).await.unwrap();

        assert_eq!(
            pin.calls,
            vec![
                MockCall::SetOutput,
                MockCall::SetValue(false),
                MockCall::SetValue(true),
                MockCall::SetInput,
            ]
        );
    }

    struct MockDtr {
        calls: Vec<bool>,
    }

    impl MockDtr {
        fn new() -> Self {
            Self { calls: Vec::new() }
        }
    }

    impl DtrControl for MockDtr {
        fn set_dtr(&mut self, value: bool) -> Result<(), std::io::Error> {
            self.calls.push(value);
            Ok(())
        }
    }

    #[tokio::test]
    async fn dtr_reset_sequence() {
        let mut dtr = MockDtr::new();

        mpipe_reset_dtr(&mut dtr).await.unwrap();

        assert_eq!(dtr.calls, vec![true, false]);
    }
}
