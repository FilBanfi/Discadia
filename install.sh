#!/bin/bash

# Discadia Installer

set -o pipefail

VERBOSE=false
if [[ "$1" == "-v" ]]; then
    VERBOSE=true
fi

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

# FIX: se lanciato con sudo, $USER è root. Usiamo SUDO_USER se presente.
REAL_USER="${SUDO_USER:-$USER}"

run_cmd() {
    local desc="$1"
    shift
    local cmd=("$@")
    
    if $VERBOSE; then
        echo -e "${YELLOW}→ ${desc}${NC}"
        "${cmd[@]}"
        local status=$?
        if [ $status -ne 0 ]; then
            echo -e "${RED}✗ Failed: ${desc} (exit code: ${status})${NC}"
            exit 1
        fi
        echo -e "${GREEN}✓ ${desc}${NC}"
    else
        local output
        output=$("${cmd[@]}" 2>&1)
        local status=$?
        if [ $status -ne 0 ]; then
            echo -e "${RED}✗ Failed: ${desc}${NC}"
            echo -e "${RED}Error output:${NC}"
            echo "$output" | head -20
            echo ""
            echo "Run './install.sh -v' for verbose output."
            exit 1
        fi
    fi
}

echo "╔═══════════════════════════════════════╗"
echo "║       Discadia Installer v0.1.0       ║"
echo "╚═══════════════════════════════════════╝"
echo ""

read -p "Install Discadia? [y/N] " confirm
if [[ ! "$confirm" =~ ^[Yy]$ ]]; then
    echo "Installation cancelled."
    exit 0
fi

echo ""

# 1. Update package list
if ! $VERBOSE; then echo "Updating package list..."; fi
run_cmd "Update package list" sudo apt-get update -qq

# 2. Install build dependencies ONLY
# (emulators are installed separately via Discadia Store)
if ! $VERBOSE; then echo "Installing build dependencies..."; fi
DEPS=(build-essential curl eject libudev-dev pkg-config)
run_cmd "Install build dependencies" sudo apt-get install -y "${DEPS[@]}"

# 3. Install Rust if needed
if ! command -v rustc &> /dev/null; then
    if ! $VERBOSE; then echo "Installing Rust..."; fi
    
    output=$(curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y 2>&1)
    local_status=$?
    
    if [ $local_status -ne 0 ]; then
        echo -e "${RED}✗ Failed to install Rust${NC}"
        if ! $VERBOSE; then
            echo -e "${RED}Error output:${NC}"
            echo "$output" | head -20
        fi
        exit 1
    fi
    export PATH="$HOME/.cargo/bin:$PATH"
    
    if ! $VERBOSE; then echo -e "${GREEN}✓ Rust installed${NC}"; fi
else
    if ! $VERBOSE; then echo -e "${GREEN}✓ Rust already installed${NC}"; fi
fi

# 4. Build with real progress bar
if ! $VERBOSE; then echo "Building Discadia..."; fi

BUILD_LOG=$(mktemp)
trap "rm -f $BUILD_LOG" EXIT

ESTIMATED_CRATES=350

if $VERBOSE; then
    cargo build --release
    BUILD_STATUS=$?
else
    cargo build --release > "$BUILD_LOG" 2>&1 &
    BUILD_PID=$!
    
    COMPILED=0
    
    while kill -0 $BUILD_PID 2>/dev/null; do
        CURRENT=$(grep -c "^   Compiling " "$BUILD_LOG" 2>/dev/null)
        CURRENT=${CURRENT:-0}
        if [ "$CURRENT" != "$COMPILED" ]; then
            COMPILED=$CURRENT
        fi
        
        if grep -q "^    Finished " "$BUILD_LOG" 2>/dev/null; then break; fi
        if grep -q "^error" "$BUILD_LOG" 2>/dev/null; then break; fi
        
        PROGRESS=$((COMPILED * 95 / ESTIMATED_CRATES))
        if [ $PROGRESS -gt 95 ]; then PROGRESS=95; fi
        
        FILLED=$((PROGRESS / 5))
        EMPTY=$((20 - FILLED))
        
        BAR=""
        for ((i=0; i<FILLED; i++)); do BAR+="█"; done
        EMPTY_BAR=""
        for ((i=0; i<EMPTY; i++)); do EMPTY_BAR+="░"; done
        
        printf "\r  [%s%s] %d%% (%d crates)" "$BAR" "$EMPTY_BAR" "$PROGRESS" "$COMPILED"
        sleep 0.5
    done
    
    wait $BUILD_PID
    BUILD_STATUS=$?
    
    if [ $BUILD_STATUS -eq 0 ]; then
        printf "\r  [████████████████████] 100%% (%d crates)          \n" "$COMPILED"
    fi
fi

if [ $BUILD_STATUS -ne 0 ]; then
    echo ""
    echo -e "${RED}✗ Build failed${NC}"
    echo ""
    echo "Error log (last 30 lines):"
    echo "─────────────────────────────────────────"
    tail -30 "$BUILD_LOG"
    echo "─────────────────────────────────────────"
    echo ""
    echo "Run './install.sh -v' for full verbose output."
    exit 1
fi

if ! $VERBOSE; then echo -e "${GREEN}✓ Build complete${NC}"; fi

# 5. Install binary
if ! $VERBOSE; then echo "Installing binary..."; fi

if [ ! -f "target/release/discadia" ]; then
    echo -e "${RED}✗ Binary not found: target/release/discadia${NC}"
    exit 1
fi

run_cmd "Install binary" sudo cp target/release/discadia /usr/local/bin/discadia
run_cmd "Set permissions" sudo chmod +x /usr/local/bin/discadia

# 6. Configure auto-login
if ! $VERBOSE; then echo "Configuring auto-login..."; fi
run_cmd "Set default target" sudo systemctl set-default multi-user.target
run_cmd "Create getty override dir" sudo mkdir -p /etc/systemd/system/getty@tty1.service.d

# FIX: usa REAL_USER invece di $USER (che sarebbe root se lanciato con sudo)
OVERRIDE_CONTENT="[Service]
ExecStart=
ExecStart=-/sbin/agetty --autologin $REAL_USER --noclear %I \$TERM
"

echo "$OVERRIDE_CONTENT" | run_cmd "Write getty override" sudo tee /etc/systemd/system/getty@tty1.service.d/override.conf

# FIX: reload systemd + enable getty, altrimenti l'override viene ignorato al reboot
run_cmd "Reload systemd" sudo systemctl daemon-reload
run_cmd "Enable getty tty1" sudo systemctl enable getty@tty1.service

# 7. Hardware groups (controller + video + audio)
# FIX: senza questi gruppi, il controller non è leggibile e fceux crasha con 134
if ! $VERBOSE; then echo "Configuring hardware access..."; fi
run_cmd "Add user to hardware groups" sudo usermod -aG video,input,audio,plugdev "$REAL_USER"

# 8. Create controller config directory and default mapping
# FIX: crea la struttura per il JSON controller (letto da launcher e store)
if ! $VERBOSE; then echo "Setting up controller configuration..."; fi
run_cmd "Create config directory" sudo mkdir -p /etc/discadia
run_cmd "Set config permissions" sudo chmod 755 /etc/discadia

# Default controller mapping (Xbox standard). 
# The "Controller Config" CD will overwrite this with your actual button IDs.
CONTROLLER_JSON='{
  "up":      { "axis": 1, "sign": -1 },
  "down":    { "axis": 1, "sign":  1 },
  "left":    { "axis": 0, "sign": -1 },
  "right":   { "axis": 0, "sign":  1 },
  "confirm": { "button": 0 },
  "cancel":  { "button": 1 },
  "select":  { "button": 8 },
  "start":   { "button": 9 },
  "l1": { "button": 4 },
  "r1": { "button": 5 },
  "l2": { "button": 6 },
  "r2": { "button": 7 },
  "l3": { "button": 10 },
  "r3": { "button": 11 }
}'

echo "$CONTROLLER_JSON" | run_cmd "Write default controller mapping" sudo tee /etc/discadia/controller.json
run_cmd "Set controller.json permissions" sudo chmod 644 /etc/discadia/controller.json

# 9. Auto-start (avoid duplicates)
if ! $VERBOSE; then echo "Setting up auto-start..."; fi

if [ -f "$HOME/.bash_profile" ]; then
    if grep -q "^sudo discadia$" "$HOME/.bash_profile" 2>/dev/null; then
        if $VERBOSE; then echo "Auto-start already configured"; fi
    else
        echo "sudo discadia" >> "$HOME/.bash_profile"
        if $VERBOSE; then echo "Added auto-start to .bash_profile"; fi
    fi
else
    echo "sudo discadia" > "$HOME/.bash_profile"
    if $VERBOSE; then echo "Created .bash_profile with auto-start"; fi
fi

echo ""
echo "╔═══════════════════════════════════════╗"
echo "║          Installation Complete        ║"
echo "╚═══════════════════════════════════════╝"
echo ""
echo "Discadia will start automatically on next boot."
echo "To start manually: sudo discadia"
echo ""
echo "┌─ Extras & Documentation ─────────────────────────────────────┐"
echo "│                                                              │"
echo "│  DiscadiaPlus: https://github.com/FilBanfi/DiscadiaPlus      │"
echo "│  Companion apps, tutorials, guides, and additional tools.    │"
echo "│                                                              │"
echo "└──────────────────────────────────────────────────────────────┘"
echo ""
echo "Available companion CDs (from DiscadiaPlus):"
echo ""
echo "  • Controller Config CD"
echo "    Remap buttons for your specific gamepad."
echo "    Writes to: /etc/discadia/controller.json"
echo ""
echo "  • Store CD"
echo "    Install emulators and update the system."
echo ""
echo "─────────────────────────────────────────────────────────"
echo "Discover more projects by FilBanfi on filbanfi.github.io!"
echo "─────────────────────────────────────────────────────────"
echo ""
echo "Reboot your Raspberry Pi to begin."
