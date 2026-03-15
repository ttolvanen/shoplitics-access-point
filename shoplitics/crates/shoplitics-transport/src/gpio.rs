//! GPIO pin abstraction for hardware control.
//!
//! Provides a trait for GPIO pin operations and multiple implementations:
//! - `GpiodPin` (Linux only) — production implementation using libgpiod
//! - `StubPin` — no-op implementation for desktop/testing
//! - `MockPin` — records calls for test assertions

/// Trait for controlling a GPIO pin.
pub trait GpioPin: Send + Sync {
    /// Set pin direction to output.
    fn set_output(&mut self) -> Result<(), GpioError>;
    /// Set pin direction to input.
    fn set_input(&mut self) -> Result<(), GpioError>;
    /// Set pin value (true = high, false = low).
    fn set_value(&mut self, value: bool) -> Result<(), GpioError>;
    /// Get pin value.
    fn get_value(&self) -> Result<bool, GpioError>;
}

#[derive(Debug, thiserror::Error)]
pub enum GpioError {
    #[error("GPIO I/O error: {0}")]
    Io(#[from] std::io::Error),
    #[error("GPIO not available: {0}")]
    NotAvailable(String),
}

// ---------------------------------------------------------------------------
// Production implementation using libgpiod (Linux only)
// ---------------------------------------------------------------------------

#[cfg(target_os = "linux")]
mod gpiod_impl {
    use super::{GpioError, GpioPin};

    /// Production GPIO pin using the `gpiod` crate (Linux character device API).
    pub struct GpiodPin {
        chip_name: String,
        line_offset: u32,
        output_line: Option<gpiod::Lines<gpiod::Output>>,
        input_line: Option<gpiod::Lines<gpiod::Input>>,
    }

    impl GpiodPin {
        /// Create a new GpiodPin for the given chip and line offset.
        ///
        /// Example: `GpiodPin::new("gpiochip0", 0)` for GPIO 0 on the first chip.
        pub fn new(chip_name: &str, line_offset: u32) -> Self {
            Self {
                chip_name: chip_name.to_owned(),
                line_offset,
                output_line: None,
                input_line: None,
            }
        }

        fn open_chip(&self) -> Result<gpiod::Chip, GpioError> {
            gpiod::Chip::new(&self.chip_name).map_err(|e| {
                GpioError::NotAvailable(format!(
                    "failed to open GPIO chip '{}': {}",
                    self.chip_name, e
                ))
            })
        }
    }

    impl GpioPin for GpiodPin {
        fn set_output(&mut self) -> Result<(), GpioError> {
            self.input_line = None;
            let chip = self.open_chip()?;
            let opts = gpiod::Options::output([self.line_offset])
                .consumer("shoplitics");
            let line = chip.request_lines(opts).map_err(|e| {
                GpioError::Io(std::io::Error::new(std::io::ErrorKind::Other, e.to_string()))
            })?;
            self.output_line = Some(line);
            Ok(())
        }

        fn set_input(&mut self) -> Result<(), GpioError> {
            self.output_line = None;
            let chip = self.open_chip()?;
            let opts = gpiod::Options::input([self.line_offset])
                .consumer("shoplitics");
            let line = chip.request_lines(opts).map_err(|e| {
                GpioError::Io(std::io::Error::new(std::io::ErrorKind::Other, e.to_string()))
            })?;
            self.input_line = Some(line);
            Ok(())
        }

        fn set_value(&mut self, value: bool) -> Result<(), GpioError> {
            let line = self.output_line.as_mut().ok_or_else(|| {
                GpioError::NotAvailable("pin is not in output mode".into())
            })?;
            let gpio_value = if value {
                gpiod::Active::High
            } else {
                gpiod::Active::Low
            };
            line.set_values([gpio_value]).map_err(|e| {
                GpioError::Io(std::io::Error::new(std::io::ErrorKind::Other, e.to_string()))
            })?;
            Ok(())
        }

        fn get_value(&self) -> Result<bool, GpioError> {
            let line = self.input_line.as_ref().ok_or_else(|| {
                GpioError::NotAvailable("pin is not in input mode".into())
            })?;
            let values = line.get_values::<[gpiod::Active; 1]>().map_err(|e| {
                GpioError::Io(std::io::Error::new(std::io::ErrorKind::Other, e.to_string()))
            })?;
            Ok(values[0] == gpiod::Active::High)
        }
    }
}

#[cfg(target_os = "linux")]
pub use gpiod_impl::GpiodPin;

// ---------------------------------------------------------------------------
// Stub implementation (no-op, always succeeds)
// ---------------------------------------------------------------------------

/// No-op GPIO pin that always succeeds. Useful for desktop development
/// and environments where GPIO hardware is not available.
pub struct StubPin;

impl GpioPin for StubPin {
    fn set_output(&mut self) -> Result<(), GpioError> {
        Ok(())
    }

    fn set_input(&mut self) -> Result<(), GpioError> {
        Ok(())
    }

    fn set_value(&mut self, _value: bool) -> Result<(), GpioError> {
        Ok(())
    }

    fn get_value(&self) -> Result<bool, GpioError> {
        Ok(false)
    }
}

// ---------------------------------------------------------------------------
// Mock implementation (records calls for test assertions)
// ---------------------------------------------------------------------------

/// Records all GPIO operations for test assertions.
pub struct MockPin {
    pub calls: Vec<MockCall>,
    pub value: bool,
}

#[derive(Debug, Clone, PartialEq)]
pub enum MockCall {
    SetOutput,
    SetInput,
    SetValue(bool),
    GetValue,
}

impl MockPin {
    pub fn new() -> Self {
        Self {
            calls: Vec::new(),
            value: false,
        }
    }
}

impl Default for MockPin {
    fn default() -> Self {
        Self::new()
    }
}

impl GpioPin for MockPin {
    fn set_output(&mut self) -> Result<(), GpioError> {
        self.calls.push(MockCall::SetOutput);
        Ok(())
    }

    fn set_input(&mut self) -> Result<(), GpioError> {
        self.calls.push(MockCall::SetInput);
        Ok(())
    }

    fn set_value(&mut self, value: bool) -> Result<(), GpioError> {
        self.calls.push(MockCall::SetValue(value));
        self.value = value;
        Ok(())
    }

    fn get_value(&self) -> Result<bool, GpioError> {
        // Note: cannot record call on &self, but we track the value.
        Ok(self.value)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn stub_pin_always_succeeds() {
        let mut pin = StubPin;
        assert!(pin.set_output().is_ok());
        assert!(pin.set_input().is_ok());
        assert!(pin.set_value(true).is_ok());
        assert!(pin.set_value(false).is_ok());
        assert!(pin.get_value().is_ok());
    }

    #[test]
    fn mock_pin_records_calls() {
        let mut pin = MockPin::new();

        pin.set_output().unwrap();
        pin.set_value(true).unwrap();
        pin.set_value(false).unwrap();
        pin.set_input().unwrap();

        assert_eq!(
            pin.calls,
            vec![
                MockCall::SetOutput,
                MockCall::SetValue(true),
                MockCall::SetValue(false),
                MockCall::SetInput,
            ]
        );
    }

    #[test]
    fn mock_pin_tracks_value() {
        let mut pin = MockPin::new();
        assert_eq!(pin.get_value().unwrap(), false);

        pin.set_value(true).unwrap();
        assert_eq!(pin.get_value().unwrap(), true);

        pin.set_value(false).unwrap();
        assert_eq!(pin.get_value().unwrap(), false);
    }

    #[tokio::test]
    async fn mock_pin_reset_sequence() {
        let mut pin = MockPin::new();

        crate::reset::mpipe_reset_gpio(&mut pin).await.unwrap();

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
}
