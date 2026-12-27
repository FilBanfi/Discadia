use serde::Deserialize;
use std::collections::HashMap;
use std::fs;
use std::io::Read;
use std::os::unix::io::AsRawFd;

const CONFIG_PATH: &str = "/etc/discadia/controller.json";

#[derive(Deserialize, Clone)]
pub struct InputRule {
    #[serde(rename = "type")]
    pub rule_type: String,
    pub id: u8,
    #[serde(default)]
    pub sign: i32,
    #[serde(default = "default_threshold")]
    pub threshold: i32,
}

fn default_threshold() -> i32 {
    0  // FIX: default a 0, non 16000
}

#[derive(Deserialize)]
struct Settings {
    #[serde(default = "default_button_threshold")]
    button_threshold: i32,
    #[serde(default = "default_axis_threshold")]
    axis_threshold: i32,
    #[serde(default = "default_hat_threshold")]
    hat_threshold: i32,
    #[serde(default = "default_trigger_threshold")]
    trigger_threshold: i32,
}

fn default_button_threshold() -> i32 { 1 }
fn default_axis_threshold() -> i32 { 8192 }
fn default_hat_threshold() -> i32 { 1 }
fn default_trigger_threshold() -> i32 { 128 }

#[derive(Deserialize)]
struct Config {
    #[serde(default)]
    settings: Settings,
    inputs: HashMap<String, Option<InputRule>>,
}

pub struct Controller {
    rules: HashMap<String, InputRule>,
    settings: Settings,
    file: Option<fs::File>,
}

impl Controller {
    pub fn new() -> Self {
        let (rules, settings) = Self::load_rules();
        let file = Self::open_joystick();
        if let Some(ref f) = file {
            Self::set_nonblock(f);
        }
        Self { rules, settings, file }
    }

    fn load_rules() -> (HashMap<String, InputRule>, Settings) {
        let mut rules = HashMap::new();
        let settings = Settings {
            button_threshold: default_button_threshold(),
            axis_threshold: default_axis_threshold(),
            hat_threshold: default_hat_threshold(),
            trigger_threshold: default_trigger_threshold(),
        };
        
        if let Ok(content) = fs::read_to_string(CONFIG_PATH) {
            if let Ok(config) = serde_json::from_str::<Config>(&content) {
                for (action, rule) in config.inputs {
                    if let Some(mut r) = rule {
                        // FIX: usa i threshold da settings se non specificati
                        if r.threshold == 0 {
                            match r.rule_type.as_str() {
                                "button" => r.threshold = config.settings.button_threshold,
                                "axis" => {
                                    if r.sign == 0 {
                                        r.threshold = config.settings.axis_threshold;
                                    } else if r.id == 6 || r.id == 7 {
                                        r.threshold = config.settings.hat_threshold;
                                    } else {
                                        r.threshold = config.settings.trigger_threshold;
                                    }
                                }
                                _ => {}
                            }
                        }
                        rules.insert(action, r);
                    }
                }
                return (rules, config.settings);
            }
        }
        (rules, settings)
    }

    fn open_joystick() -> Option<fs::File> {
        // FIX: prova tutti i device js*, non solo js0
        if let Ok(entries) = fs::read_dir("/dev/input") {
            let mut devices: Vec<_> = entries
                .filter_map(|e| e.ok())
                .filter(|e| e.file_name().to_string_lossy().starts_with("js"))
                .collect();
            devices.sort_by_key(|e| e.file_name());
            
            for entry in devices {
                if let Ok(f) = fs::OpenOptions::new().read(true).open(entry.path()) {
                    return Some(f);
                }
            }
        }
        None
    }

    fn set_nonblock(file: &fs::File) {
        unsafe {
            let fd = file.as_raw_fd();
            let flags = libc::fcntl(fd, libc::F_GETFL);
            if flags >= 0 {
                libc::fcntl(fd, libc::F_SETFL, flags | libc::O_NONBLOCK);
            }
        }
    }

    pub fn poll(&mut self) -> Option<String> {
        let file = self.file.as_mut()?;
        let mut buf = [0u8; 8];
        match file.read(&mut buf) {
            Ok(8) => {
                let value = i16::from_le_bytes([buf[4], buf[5]]) as i32;
                let ev_type = buf[6];
                let number = buf[7];

                if ev_type & 0x80 != 0 {
                    return None;
                }

                for (action, rule) in &self.rules {
                    match rule.rule_type.as_str() {
                        "button" => {
                            if ev_type & 0x01 != 0 && number == rule.id && value > 0 {
                                return Some(action.clone());
                            }
                        }
                        "axis" => {
                            if ev_type & 0x02 != 0 && number == rule.id {
                                if rule.sign == 0 {
                                    if value.abs() > rule.threshold {
                                        return Some(action.clone());
                                    }
                                } else {
                                    if value * rule.sign > rule.threshold {
                                        return Some(action.clone());
                                    }
                                }
                            }
                        }
                        _ => {}
                    }
                }
                None
            }
            _ => None,
        }
    }
}
