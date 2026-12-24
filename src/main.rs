// Discadia - Minimalist disc-based retro gaming launcher

use chrono::Local;
use crossterm::{
    event::{self, Event, KeyCode},
    execute,
    terminal::{disable_raw_mode, enable_raw_mode, EnterAlternateScreen, LeaveAlternateScreen, size},
};
use gilrs::Gilrs; // GILRS
use ratatui::{
    backend::CrosstermBackend,
    layout::{Alignment, Constraint, Direction, Layout},
    style::{Color, Modifier, Style},
    text::{Line, Span, Text},
    widgets::{Block, Borders, Paragraph},
    Terminal,
};
use std::io::{self, Write};
use std::path::Path;
use std::process::Command;
use std::sync::atomic::{AtomicBool, Ordering};
use std::thread;
use std::time::Duration;

const VERSION: &str = env!("CARGO_PKG_VERSION");
const MOUNT_POINT: &str = "/mnt/discadia";
const LAUNCH_FILE: &str = "launch";

static RUNNING: AtomicBool = AtomicBool::new(true);

fn main() {
    std::panic::set_hook(Box::new(|panic_info| {
        let msg = panic_info
            .payload()
            .downcast_ref::<&str>()
            .unwrap_or(&"Unknown panic")
            .to_string();
        let location = panic_info
            .location()
            .map(|l| format!("{}:{}:{}", l.file(), l.line(), l.column()))
            .unwrap_or_else(|| "Unknown".to_string());
        show_bsod(&format!("{}\nLocation: {}", msg, location));
    }));

    setup_ctrlc_handler();

    // GILRS: Inizializza il supporto ai gamepad
    let mut gilrs = Gilrs::new().expect("Failed to initialize gilrs (controller support)");

    enable_raw_mode().expect("Failed to enable raw mode");
    let mut stdout = io::stdout();
    execute!(stdout, EnterAlternateScreen).expect("Failed to enter alternate screen");
    let backend = CrosstermBackend::new(stdout);
    let mut terminal = Terminal::new(backend).expect("Failed to create terminal");

    loop {
        if !RUNNING.load(Ordering::Relaxed) {
            break;
        }

        // GILRS: Aggiorna lo stato dei controller (necessario per rilevare nuovi dispositivi)
        gilrs.update();

        match check_disc() {
            Ok(true) => {
                if let Err(e) = mount_disc() {
                    show_disk_error(&mut terminal, &mut gilrs, &format!("Mount failed: {}", e));
                    continue;
                }

                let launch_content = match read_launch_file() {
                    Ok(content) => content,
                    Err(e) => {
                        show_disk_error(&mut terminal, &mut gilrs, &e);
                        unmount_disc();
                        continue;
                    }
                };

                show_loading(&mut terminal, &mut gilrs);

                disable_raw_mode().expect("Failed to disable raw mode");
                execute!(io::stdout(), LeaveAlternateScreen).expect("Failed to leave screen");

                let exit_code = execute_launch(&launch_content);

                enable_raw_mode().expect("Failed to enable raw mode");
                execute!(io::stdout(), EnterAlternateScreen).expect("Failed to enter screen");

                if exit_code != 0 {
                    show_disk_error(
                        &mut terminal,
                        &mut gilrs,
                        &format!("Emulator exited with code {}", exit_code),
                    );
                }

                unmount_disc();
                eject_disc();
            }
            Ok(false) => {
                show_idle(&mut terminal, &mut gilrs);
                thread::sleep(Duration::from_secs(1));
            }
            Err(e) => {
                show_disk_error(&mut terminal, &mut gilrs, &format!("Disc check failed: {}", e));
                thread::sleep(Duration::from_secs(2));
            }
        }
    }

    disable_raw_mode().expect("Failed to disable raw mode");
    execute!(io::stdout(), LeaveAlternateScreen).expect("Failed to leave screen");
}

// ... [Le funzioni check_disc, mount_disc, read_launch_file, execute_launch, unmount_disc, eject_disc, count_controllers, controller_text, draw_frame restano IDENTICHE a prima] ...
// (Per brevità non le riscrivo qui, ma tienile nel tuo file)

// --- FUNZIONI UI AGGIORNATE CON GILRS ---

fn show_idle(terminal: &mut Terminal<CrosstermBackend<io::Stdout>>, gilrs: &mut Gilrs) {
    let now = Local::now();
    let time_str = now.format("%d/%m/%Y %H:%M:%S").to_string();
    let controllers = count_controllers();

    terminal
        .draw(|f| {
            let content = Text::from(vec![
                Line::from(""),
                Line::from(Span::styled("No game inserted.", Style::default().fg(Color::White).add_modifier(Modifier::BOLD))),
                Line::from(Span::styled("Insert a disk to start.", Style::default().fg(Color::White))),
            ]);
            draw_frame(f, &format!("Discadia v{}", VERSION), &time_str, &controller_text(controllers), content);
        })
        .expect("Failed to draw terminal");

    // GILRS: Consuma eventuali eventi pendenti per non bloccare il loop
    while let Some(_) = gilrs.next_event() {}
    
    // Controlla anche la tastiera per Ctrl+C (gestito dal signal handler, ma puliamo il buffer)
    if event::poll(Duration::from_millis(50)).unwrap_or(false) {
        if let Ok(_) = event::read() {}
    }
}

fn show_loading(terminal: &mut Terminal<CrosstermBackend<io::Stdout>>, gilrs: &mut Gilrs) {
    let now = Local::now();
    let time_str = now.format("%d/%m/%Y %H:%M:%S").to_string();
    let controllers = count_controllers();

    terminal
        .draw(|f| {
            let content = Text::from(vec![
                Line::from(""),
                Line::from(Span::styled("Loading...", Style::default().fg(Color::White).add_modifier(Modifier::BOLD))),
                Line::from(""),
                Line::from(Span::styled("Do not remove the disk.", Style::default().fg(Color::White))),
            ]);
            draw_frame(f, &format!("Discadia v{}", VERSION), &time_str, &controller_text(controllers), content);
        })
        .expect("Failed to draw terminal");

    while let Some(_) = gilrs.next_event() {}
    thread::sleep(Duration::from_millis(500));
}

// FIX CRITICO: Ascolta sia tastiera che controller
fn show_disk_error(terminal: &mut Terminal<CrosstermBackend<io::Stdout>>, gilrs: &mut Gilrs, message: &str) {
    let now = Local::now();
    let time_str = now.format("%d/%m/%Y %H:%M:%S").to_string();
    let controllers = count_controllers();

    terminal
        .draw(|f| {
            let content = Text::from(vec![
                Line::from(""),
                Line::from(Span::styled("DISK ERROR", Style::default().fg(Color::White).add_modifier(Modifier::BOLD))),
                Line::from(""),
                Line::from(Span::styled(message, Style::default().fg(Color::White))),
                Line::from(""),
                Line::from(Span::styled("Press any button to continue...", Style::default().fg(Color::White))), // Cambiato "key" in "button"
            ]);
            draw_frame(f, &format!("Discadia v{}", VERSION), &time_str, &controller_text(controllers), content);
        })
        .expect("Failed to draw terminal");

    // LOOP DI ATTESA INPUT (Controller + Tastiera)
    loop {
        if !RUNNING.load(Ordering::Relaxed) {
            break;
        }

        // 1. Controlla tastiera (per debug SSH / Ctrl+C)
        if event::poll(Duration::from_millis(50)).unwrap_or(false) {
            if let Ok(Event::Key(_)) = event::read() {
                break; // Qualsiasi tasto chiude l'errore
            }
        }

        // 2. Controlla Controller (GILRS)
        while let Some(gilrs::Event { event, .. }) = gilrs.next_event() {
            match event {
                // Qualsiasi pulsante premuto o levetta mossa chiude l'errore
                gilrs::ev::ButtonPressed(_, _) | gilrs::ev::ButtonRepeated(_, _) | gilrs::ev::AxisChanged(_, _, _) => {
                    return;
                }
                _ => {}
            }
        }
    }
}

// ... [show_bsod e setup_ctrlc_handler restano identiche a prima] ...
