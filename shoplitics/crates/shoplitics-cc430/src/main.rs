mod bsl;
mod firmware;

use clap::Parser;
use std::path::Path;

#[derive(Parser)]
#[command(name = "shoplitics-cc430", about = "CC430 firmware programmer")]
struct Cli {
    /// Firmware file path
    #[arg(short, long, default_value = "CC430FW")]
    file: String,

    /// Serial port
    #[arg(short, long, default_value = "/dev/ttySP1")]
    serial_port: String,

    /// Use GPIO pins for RESET/TEST (embedded)
    #[arg(short, long)]
    embedded: bool,

    /// Use DTR/RTS for RESET/TEST (desktop)
    #[arg(short, long)]
    desktop: bool,

    /// Input file is TI text format
    #[arg(short, long)]
    text: bool,

    /// Just run BSL init sequence
    #[arg(short, long)]
    init_only: bool,

    /// Just run reset sequence
    #[arg(short, long)]
    reset_only: bool,
}

fn main() -> Result<(), Box<dyn std::error::Error>> {
    let cli = Cli::parse();

    tracing_subscriber::fmt::init();

    println!("CC430 Programmer");
    println!("  File: {}", cli.file);
    println!("  Port: {}", cli.serial_port);
    println!(
        "  Mode: {}",
        if cli.embedded {
            "embedded (GPIO)"
        } else if cli.desktop {
            "desktop (DTR/RTS)"
        } else {
            "not specified"
        }
    );

    if cli.init_only {
        println!("  Action: BSL init only");
        // Actual GPIO/serial BSL entry will be added when testing on hardware
        return Ok(());
    }

    if cli.reset_only {
        println!("  Action: Reset only");
        // Actual GPIO/serial reset will be added when testing on hardware
        return Ok(());
    }

    if cli.text {
        let path = Path::new(&cli.file);
        let content = std::fs::read_to_string(path)?;
        let fw = firmware::Firmware::from_ti_text(&content)?;
        println!(
            "  Parsed TI text: {} segment(s)",
            fw.segments.len()
        );
        for seg in &fw.segments {
            println!(
                "    @{:04X}: {} bytes",
                seg.address,
                seg.data.len()
            );
        }
    } else {
        let path = Path::new(&cli.file);
        if path.exists() {
            let data = std::fs::read(path)?;
            println!("  Binary firmware: {} bytes", data.len());
        } else {
            println!("  Warning: firmware file not found: {}", cli.file);
        }
    }

    // Actual serial I/O and firmware flashing will be added when testing on hardware
    println!("  (dry run — serial I/O not yet implemented)");

    Ok(())
}
