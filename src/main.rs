// Discadia - Minimalist disc-based retro gaming launcher

use chrono::Local;
use crossterm::{
    event::{self, Event, KeyCode, KeyModifiers},
    execute,
    terminal::{disable_raw_mode, enable_raw_mode, EnterAlternateScreen, LeaveAlternateScreen, size},
};
use gilrs::Gilrs;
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
const WEBSITE_URL: &str = "filbanfi.github.io";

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

    let mut gilrs = Gilrs::new().expect("Failed to initialize gilrs");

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
                if !show_idle(&mut terminal, &mut gilrs) {
                    break;
                }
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

fn check_disc() -> Result<bool, String> {
    let path = "/sys/block/sr0/size";
    if !Path::new(path).exists() {
        return Ok(false);
    }

    let output = Command::new("cat")
        .arg(path)
        .output()
        .map_err(|e| format!("Failed to check disc: {}", e))?;

    if !output.status.success() {
        return Ok(false);
    }

    let size = String::from_utf8_lossy(&output.stdout).trim().to_string();
    Ok(!size.is_empty() && size != "0")
}

fn mount_disc() -> Result<(), String> {
    Command::new("mkdir")
        .arg("-p")
        .arg(MOUNT_POINT)
        .output()
        .map_err(|e| format!("Failed to create mount point: {}", e))?;

    let _ = Command::new("/bin/umount").arg(MOUNT_POINT).output();

    let output = Command::new("/bin/mount")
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
    let output = Command::new("sh")
        .arg("-c")
        .env("PATH", "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin:/usr/games")
        .env("SDL_VIDEODRIVER", "drm")
        .arg(command)
        .status();
    
    match output {
        Ok(status) => status.code().unwrap_or(1),
        Err(_) => 1,
    }
}

fn unmount_disc() {
    let _ = Command::new("/bin/umount").arg(MOUNT_POINT).output();
}

fn eject_disc() {
    let _ = Command::new("/usr/bin/eject").arg("/dev/sr0").output();
}

fn count_controllers() -> usize {
    let entries = std::fs::read_dir("/dev/input");
    match entries {
        Ok(dir) => dir
            .filter_map(|e| e.ok())
            .filter(|e| e.file_name().to_string_lossy().starts_with("js"))
            .count(),
        Err(_) => 0,
    }
}

fn controller_text(n: usize) -> String {
    match n {
        0 => "No controllers connected".to_string(),
        1 => "1 controller connected".to_string(),
        _ => format!("{} controllers connected", n),
    }
}

fn draw_frame(
    f: &mut ratatui::Frame,
    top_left: &str,
    top_right: &str,
    bottom: &str,
    content: Text,
) {
    let chunks = Layout::default()
        .direction(Direction::Vertical)
        .constraints([
            Constraint::Length(3),
            Constraint::Min(10),
            Constraint::Length(3),
        ])
        .split(f.area());

    // Top bar: nome a sinistra, data a destra
    let top_inner = Layout::default()
        .direction(Direction::Horizontal)
        .constraints([Constraint::Min(0), Constraint::Length(24)])
        .split(chunks[0]);

    let top_left_widget = Paragraph::new(Line::from(Span::styled(
        format!(" {} ", top_left),
        Style::default().fg(Color::White).add_modifier(Modifier::BOLD),
    )))
    .block(Block::default().borders(Borders::ALL).border_style(Style::default().fg(Color::White)));
    f.render_widget(top_left_widget, top_inner[0]);

    let top_right_widget = Paragraph::new(Line::from(Span::styled(
        format!("{} ", top_right),
        Style::default().fg(Color::White).add_modifier(Modifier::BOLD),
    )))
    .alignment(Alignment::Right)
    .block(Block::default().borders(Borders::ALL).border_style(Style::default().fg(Color::White)));
    f.render_widget(top_right_widget, top_inner[1]);

    // Content: centrato orizzontalmente e verticalmente
    let content_height = content.height() as u16;
    let available_height = chunks[1].height.saturating_sub(2);
    let vertical_padding = available_height.saturating_sub(content_height) / 2;

    let mut padded_content = Text::default();
    for _ in 0..vertical_padding {
        padded_content.lines.push(Line::from(""));
    }
    padded_content.lines.extend(content.lines);

    let content_widget = Paragraph::new(padded_content)
        .alignment(Alignment::Center)
        .block(Block::default().borders(Borders::ALL).border_style(Style::default().fg(Color::White)));
    f.render_widget(content_widget, chunks[1]);

    // Bottom bar: controller a sinistra, sito a destra
    let bottom_inner = Layout::default()
        .direction(Direction::Horizontal)
        .constraints([Constraint::Min(0), Constraint::Length(24)])
        .split(chunks[2]);

    let bottom_left_widget = Paragraph::new(Line::from(Span::styled(
        format!(" {} ", bottom),
        Style::default().fg(Color::White),
    )))
    .block(Block::default().borders(Borders::ALL).border_style(Style::default().fg(Color::White)));
    f.render_widget(bottom_left_widget, bottom_inner[0]);

    let bottom_right_widget = Paragraph::new(Line::from(Span::styled(
        format!(" {} ", WEBSITE_URL),
        Style::default().fg(Color::White),
    )))
    .alignment(Alignment::Right)
    .block(Block::default().borders(Borders::ALL).border_style(Style::default().fg(Color::White)));
    f.render_widget(bottom_right_widget, bottom_inner[1]);
}
fn show_idle(terminal: &mut Terminal<CrosstermBackend<io::Stdout>>, gilrs: &mut Gilrs) -> bool {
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

    while let Some(_) = gilrs.next_event() {}

    if event::poll(Duration::from_millis(50)).unwrap_or(false) {
        if let Ok(Event::Key(key)) = event::read() {
            if key.code == KeyCode::Char('c') && key.modifiers.contains(KeyModifiers::CONTROL) {
                return false;
            }
        }
    }

    true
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
                Line::from(Span::styled("Press any button to continue...", Style::default().fg(Color::White))),
            ]);
            draw_frame(f, &format!("Discadia v{}", VERSION), &time_str, &controller_text(controllers), content);
        })
        .expect("Failed to draw terminal");

    loop {
        if !RUNNING.load(Ordering::Relaxed) {
            break;
        }

        if event::poll(Duration::from_millis(50)).unwrap_or(false) {
            if let Ok(Event::Key(_)) = event::read() {
                break;
            }
        }

        while let Some(_) = gilrs.next_event() {
            return;
        }
    }
}

fn show_bsod(message: &str) {
    let _ = disable_raw_mode();
    let _ = execute!(io::stdout(), LeaveAlternateScreen);

    let (width, _) = size().unwrap_or((80, 24));
    let w = width as usize;
    let border = "┌".to_string() + &"─".repeat(w.saturating_sub(2)) + "┐";
    let border_end = "└".to_string() + &"─".repeat(w.saturating_sub(2)) + "┘";
    let empty_line = "│".to_string() + &" ".repeat(w.saturating_sub(2)) + "│";

    println!("\x1b[2J\x1b[H");
    println!("{}", border);
    println!("{}", empty_line);
    println!("│  A FATAL ERROR HAS OCCURRED");
    println!("{}", empty_line);
    println!("│  Discadia has encountered an unexpected error.");
    println!("{}", empty_line);
    println!("│  Error details:");

    for msg_line in message.lines() {
        println!("│    {}", msg_line);
    }

    println!("{}", empty_line);
    println!("│  The system will restart in:");
    println!("{}", empty_line);

    for i in (1..=5).rev() {
        let countdown = format!("  {} seconds...", i);
        let padding = w.saturating_sub(countdown.len() + 2);
        print!("\r│{}{}│", countdown, " ".repeat(padding));
        io::stdout().flush().unwrap();
        thread::sleep(Duration::from_secs(1));
    }

    println!("\n{}", border_end);

    let _ = Command::new("/sbin/reboot").output();
    std::process::exit(1);
}

fn setup_ctrlc_handler() {
    ctrlc::set_handler(|| {
        RUNNING.store(false, Ordering::Relaxed);
    })
    .expect("Failed to set Ctrl+C handler");
}
