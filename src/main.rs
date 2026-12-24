use chrono::Local;
use crossterm::{
    event::{self, Event, KeyCode, KeyModifiers},
    execute,
    terminal::{disable_raw_mode, enable_raw_mode, EnterAlternateScreen, LeaveAlternateScreen},
};
use ratatui::{
    backend::CrosstermBackend,
    layout::{Alignment, Constraint, Direction, Layout},
    style::{Color, Modifier, Style},
    text::{Line, Span, Text},
    widgets::{Block, Borders, Paragraph},
    Terminal,
};
use std::io::{self, Write};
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

    enable_raw_mode().expect("Failed to enable raw mode");
    let mut stdout = io::stdout();
    execute!(stdout, EnterAlternateScreen).expect("Failed to enter alternate screen");
    let backend = CrosstermBackend::new(stdout);
    let mut terminal = Terminal::new(backend).expect("Failed to create terminal");

    loop {
        if !RUNNING.load(Ordering::Relaxed) {
            break;
        }

        match check_disc() {
            Ok(true) => {
                if let Err(e) = mount_disc() {
                    show_disk_error(&terminal, &format!("Mount failed: {}", e));
                    continue;
                }

                let launch_content = match read_launch_file() {
                    Ok(content) => content,
                    Err(e) => {
                        show_disk_error(&terminal, &e);
                        unmount_disc();
                        continue;
                    }
                };

                show_loading(&terminal, &launch_content);

                disable_raw_mode().expect("Failed to disable raw mode");
                execute!(io::stdout(), LeaveAlternateScreen).expect("Failed to leave screen");

                let exit_code = execute_launch(&launch_content);

                enable_raw_mode().expect("Failed to enable raw mode");
                execute!(io::stdout(), EnterAlternateScreen).expect("Failed to enter screen");

                if exit_code != 0 {
                    show_disk_error(
                        &terminal,
                        &format!("Emulator exited with code {}", exit_code),
                    );
                }

                unmount_disc();
                eject_disc();
            }
            Ok(false) => {
                if !show_idle(&mut terminal) {
                    break;
                }
            }
            Err(e) => {
                show_disk_error(&terminal, &format!("Disc check failed: {}", e));
            }
        }
    }

    disable_raw_mode().expect("Failed to disable raw mode");
    execute!(io::stdout(), LeaveAlternateScreen).expect("Failed to leave screen");
}

fn check_disc() -> Result<bool, String> {
    let output = Command::new("cat")
        .arg("/sys/block/sr0/size")
        .output()
        .map_err(|e| format!("Failed to check disc: {}", e))?;

    let size = String::from_utf8_lossy(&output.stdout).trim().to_string();
    Ok(size != "0")
}

fn mount_disc() -> Result<(), String> {
    Command::new("mkdir")
        .arg("-p")
        .arg(MOUNT_POINT)
        .output()
        .map_err(|e| format!("Failed to create mount point: {}", e))?;

    let output = Command::new("mount")
        .args(&["/dev/sr0", MOUNT_POINT])
        .output()
        .map_err(|e| format!("Failed to mount disc: {}", e))?;

    if !output.status.success() {
        let stderr = String::from_utf8_lossy(&output.stderr);
        return Err(format!("Mount failed: {}", stderr.trim()));
    }

    Ok(())
}

fn read_launch_file() -> Result<String, String> {
    let path = format!("{}/{}", MOUNT_POINT, LAUNCH_FILE);

    let content =
        std::fs::read_to_string(&path).map_err(|e| format!("Failed to read launch file: {}", e))?;

    let trimmed = content.trim();
    if trimmed.is_empty() {
        return Err("Launch file is empty".to_string());
    }

    Ok(trimmed.to_string())
}

fn execute_launch(command: &str) -> i32 {
    let output = Command::new("sh").arg("-c").arg(command).status();

    match output {
        Ok(status) => status.code().unwrap_or(1),
        Err(e) => {
            eprintln!("Failed to execute: {}", e);
            1
        }
    }
}

fn unmount_disc() {
    let _ = Command::new("umount").arg(MOUNT_POINT).output();
}

fn eject_disc() {
    let _ = Command::new("eject").arg("/dev/sr0").output();
}

fn count_controllers() -> usize {
    let output = Command::new("ls").arg("/dev/input/js*").output();

    match output {
        Ok(out) => {
            let stdout = String::from_utf8_lossy(&out.stdout);
            stdout.lines().count()
        }
        Err(_) => 0,
    }
}

fn draw_frame(
    f: &mut ratatui::Frame,
    top_left: &str,
    top_right: &str,
    bottom: &str,
    content: Text,
) {
    let size = f.size();

    let chunks = Layout::default()
        .direction(Direction::Vertical)
        .constraints([
            Constraint::Length(3),
            Constraint::Min(10),
            Constraint::Length(3),
        ])
        .split(size);

    let top_bar = Paragraph::new(Line::from(vec![
        Span::styled(
            format!(" {} ", top_left),
            Style::default()
                .fg(Color::White)
                .add_modifier(Modifier::BOLD),
        ),
        Span::raw(" "),
        Span::styled(top_right.to_string(), Style::default().fg(Color::White)),
    ]))
    .block(
        Block::default()
            .borders(Borders::ALL)
            .border_style(Style::default().fg(Color::White)),
    );
    f.render_widget(top_bar, chunks[0]);

    let content_widget = Paragraph::new(content)
        .alignment(Alignment::Center)
        .block(
            Block::default()
                .borders(Borders::ALL)
                .border_style(Style::default().fg(Color::White)),
        );
    f.render_widget(content_widget, chunks[1]);

    let bottom_bar = Paragraph::new(Line::from(Span::styled(
        format!(" {} ", bottom),
        Style::default().fg(Color::White),
    )))
    .block(
        Block::default()
            .borders(Borders::ALL)
            .border_style(Style::default().fg(Color::White)),
    );
    f.render_widget(bottom_bar, chunks[2]);
}

fn show_idle(terminal: &mut Terminal<CrosstermBackend<io::Stdout>>) -> bool {
    let now = Local::now();
    let time_str = now.format("%d/%m/%Y %H:%M:%S").to_string();
    let controllers = count_controllers();

    terminal
        .draw(|f| {
            let content = Text::from(vec![
                Line::from(""),
                Line::from(Span::styled(
                    "No game inserted.",
                    Style::default()
                        .fg(Color::White)
                        .add_modifier(Modifier::BOLD),
                )),
                Line::from(Span::styled(
                    "Insert a disk to start.",
                    Style::default().fg(Color::White),
                )),
                Line::from(""),
                Line::from(Span::styled(
                    "[Q] Quit",
                    Style::default().fg(Color::White),
                )),
            ]);

            draw_frame(
                f,
                &format!("Discadia v{}", VERSION),
                &time_str,
                &format!("{} controller(s) connected", controllers),
                content,
            );
        })
        .expect("Failed to draw terminal");

    if event::poll(Duration::from_secs(2)).unwrap_or(false) {
        if let Ok(Event::Key(key)) = event::read() {
            if key.code == KeyCode::Char('q') || key.code == KeyCode::Char('Q') {
                return false;
            }
        }
    }

    true
}

fn show_loading(terminal: &Terminal<CrosstermBackend<io::Stdout>>, _command: &str) {
    let now = Local::now();
    let time_str = now.format("%d/%m/%Y %H:%M:%S").to_string();
    let controllers = count_controllers();

    terminal
        .draw(|f| {
            let content = Text::from(vec![
                Line::from(""),
                Line::from(Span::styled(
                    "Loading...",
                    Style::default()
                        .fg(Color::White)
                        .add_modifier(Modifier::BOLD),
                )),
                Line::from(""),
                Line::from(Span::styled(
                    "Do not remove the disk.",
                    Style::default().fg(Color::White),
                )),
            ]);

            draw_frame(
                f,
                &format!("Discadia v{}", VERSION),
                &time_str,
                &format!("{} controller(s) connected", controllers),
                content,
            );
        })
        .expect("Failed to draw terminal");

    thread::sleep(Duration::from_millis(500));
}

fn show_disk_error(terminal: &Terminal<CrosstermBackend<io::Stdout>>, message: &str) {
    let now = Local::now();
    let time_str = now.format("%d/%m/%Y %H:%M:%S").to_string();
    let controllers = count_controllers();

    terminal
        .draw(|f| {
            let content = Text::from(vec![
                Line::from(""),
                Line::from(Span::styled(
                    "DISK ERROR",
                    Style::default()
                        .fg(Color::White)
                        .add_modifier(Modifier::BOLD),
                )),
                Line::from(""),
                Line::from(Span::styled(message, Style::default().fg(Color::White))),
                Line::from(""),
                Line::from(Span::styled(
                    "Press any key to continue...",
                    Style::default().fg(Color::White),
                )),
            ]);

            draw_frame(
                f,
                &format!("Discadia v{}", VERSION),
                &time_str,
                &format!("{} controller(s) connected", controllers),
                content,
            );
        })
        .expect("Failed to draw terminal");

    loop {
        if event::poll(Duration::from_millis(100)).unwrap_or(false) {
            if let Ok(Event::Key(_)) = event::read() {
                break;
            }
        }
    }
}

fn show_bsod(message: &str) {
    let _ = disable_raw_mode();
    let _ = execute!(io::stdout(), LeaveAlternateScreen);

    println!("\x1b[2J\x1b[H");
    println!("┌─ Discadia v{} ──────────────────────────────────────────────────────┐", VERSION);
    println!("│                                                                       │");
    println!("│  A FATAL ERROR HAS OCCURRED                                           │");
    println!("│                                                                       │");
    println!("│  Discadia has been stopped to prevent damage to your system.          │");
    println!("│                                                                       │");
    println!("│  Error: {}│", message);
    println!("│                                                                       │");
    println!("│  The system will restart in:                                          │");
    println!("│                                                                       │");

    for i in (1..=5).rev() {
        print!("\r│  {} seconds...                                                              │", i);
        io::stdout().flush().unwrap();
        thread::sleep(Duration::from_secs(1));
    }

    println!("\n└───────────────────────────────────────────────────────────────────────┘");

    let _ = Command::new("sudo").arg("reboot").output();
    std::process::exit(1);
}

fn setup_ctrlc_handler() {
    ctrlc::set_handler(|| {
        RUNNING.store(false, Ordering::Relaxed);
    })
    .expect("Failed to set Ctrl+C handler");
}
