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
    16000
}

#[derive(Deserialize)]
struct Config {
    inputs: HashMap<String, Option<InputRule>>,
}

pub struct Controller {
    rules: HashMap<String, InputRule>,
    file: Option<fs::File>,
}

impl Controller {
    pub fn new() -> Self {
        let rules = Self::load_rules();
        let file = Self::open_joystick();
        if let Some(ref f) = file {
            Self::set_nonblock(f);
        }
        Self { rules, file }
    }

    fn load_rules() -> HashMap<String, InputRule> {
        let mut rules = HashMap::new();
        if let Ok(content) = fs::read_to_string(CONFIG_PATH) {
            if let Ok(config) = serde_json::from_str::<Config>(&content) {
                for (action, rule) in config.inputs {
                    if let Some(r) = rule {
                        rules.insert(action, r);
                    }
                }
            }
        }
        rules
    }

    fn open_joystick() -> Option<fs::File> {
        if let Ok(f) = fs::OpenOptions::new().read(true).open("/dev/input/js0") {
            return Some(f);
        }
        if let Ok(entries) = fs::read_dir("/dev/input") {
            for entry in entries.flatten() {
                let name = entry.file_name();
                if name.to_string_lossy().starts_with("js") {
                    if let Ok(f) = fs::OpenOptions::new().read(true).open(entry.path()) {
                        return Some(f);
                    }
                }
            }
        }
        None
    }

    fn set_nonblock(file: &fs::File) {
        unsafe {
            let fd = file.as_raw_fd();
            let flags = libc::fcntl(fd, libc::F_GETFL);
            libc::fcntl(fd, libc::F_SETFL, flags | libc::O_NONBLOCK);
        }
    }

    /// Returns the name of the action triggered, or None if no event.
    pub fn poll(&mut self) -> Option<String> {
        let file = self.file.as_mut()?;
        let mut buf = [0u8; 8];
        match file.read(&mut buf) {
            Ok(8) => {
                let value = i16::from_le_bytes([buf[4], buf[5]]) as i32;
                let ev_type = buf[6];
                let number = buf[7];

                // Filter init events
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
                                    // Continuous axis (stick), check if moved beyond threshold
                                    if value.abs() > rule.threshold {
                                        return Some(action.clone());
                                    }
                                } else {
                                    // Directional axis, check sign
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
            _ => None, // WouldBlock or error
        }
    }
}
