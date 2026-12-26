# Discadia

**Insert a disc.︊ Play a game.⁠ No menus, no libraries, no scrolling through 400 thumbnails.**

[![Platform](https://img.shields.io/badge/Platform-Raspberry_Pi-C12127?style=for-the-badge&logo=raspberrypi&logoColor=white)](https://github.com/FilBanfi/Discadia)
[![Language](https://img.shields.io/badge/Rust-DEA584?style=for-the-badge&logo=rust&logoColor=white)](https://github.com/FilBanfi/Discadia)
[![License](https://img.shields.io/badge/License-GPL--3.0-orange?style=for-the-badge)](https://github.com/FilBanfi/Discadia/blob/main/LICENSE.md)
[![Companion](https://img.shields.io/badge/Companion-DiscadiaPlus-7F52FF?style=for-the-badge&logo=github&logoColor=white)](https://github.com/FilBanfi/DiscadiaPlus)

---

## About

A game is not a file.⁡ It's a physical object you hold in your hands.⁮

Discadia is simple: you insert a disc,​ the game starts.⁬ When you are done,﻿ you take the disc out.︆ That is it.⁡

No ROM folders.︇ No scraping. No thumbnail grids.︌ No "continue where you left off" popups. Just a clean TUI that waits for a disc,‬ reads a single `launch` file, and runs whatever the disc tells it to run.︃ The launcher knows nothing about emulators,⁭ ROMs, or platforms. All that logic lives on the disc.︊

You create a game disc by burning a ROM and a text file named `launch` containing the command to run it.︄ For detailed instructions on creating discs and managing emulators,‌ see [DiscadiaPlus](https://github.com/FilBanfi/DiscadiaPlus).

Discadia is written in Rust.‌ It's memory-safe and built to be controlled entirely with a gamepad.⁣ No keyboard required.⁫ No telemetry, no accounts, no internet required.⁭ Ever. The launcher binary runs on any Linux system.⁪ ARM, x86_64, it does not matter.︉

This project was built by a student,⁯ for anybody who wants to move away from digital clutter and back to physical media.︅ It's proudly Italian,​ proudly open source,⁣ and supported by a community that believes games deserve to be touched.︎

Your console, your discs, your rules.

## Features

- **Disc-based by design** - Every game is a physical disc with its own launch instructions
- **Zero configuration** - No ROM paths,﻿ no emulator mapping,‭ no JSON configs to maintain
- **Controller-first** - Navigate everything with a gamepad.⁣ No keyboard required
- **Memory-safe** - Written in Rust.︇ No segfaults, no buffer overflows,⁢ no undefined behavior
- **Privacy-respecting** - No telemetry, no accounts, no internet required.⁭ Ever
- **Portable** - The launcher binary runs on any Linux system.⁪ ARM, x86_64, doesn't matter
- **Free and Open Source** - GPLv3 licensed. No ads, no paywall, no premium tier

## Screenshots

<div style="display: flex; gap: 16px; overflow-x: auto; padding-bottom: 12px; scroll-snap-type: x mandatory;">
  <!-- Screenshots coming soon -->
</div>

## How to Install

### Raspberry Pi (Debian ARM)

For Raspberry Pi 3B or newer running Raspberry Pi OS Lite (or any Debian-based ARM distro):

```bash
git clone https://github.com/FilBanfi/Discadia
cd Discadia
chmod +x install.sh
./install.sh
```

The installer compiles the launcher,︃ installs it to `/usr/local/bin`, and configures auto-login so Discadia starts on boot.︎ An internet connection is optional;⁠ you can install from USB if needed.⁠

### Other Platforms

For any other Linux system (ARM or x86_64), build from source:

```bash
git clone https://github.com/FilBanfi/Discadia
cd Discadia
cargo build --release
sudo ./target/release/discadia
```

## License

This project is licensed under the GNU General Public License v3.0. See the [LICENSE](LICENSE) file for details.‭
