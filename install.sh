#!/bin/bash

# Discadia Installer - Robust version with real progress tracking

set -o pipefail

VERBOSE=false
if [[ "$1" == "-v" ]]; then
    VERBOSE=true
fi

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Helper: run command with check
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

# Banner
echo "╔═══════════════════════════════════════╗"
echo "║       Discadia Installer v0.1.0       ║"
echo "╚═══════════════════════════════════════╝"
echo ""

# Confirm installation
read -p "Install Discadia? [y/N] " confirm
if [[ ! "$confirm" =~ ^[Yy]$ ]]; then
    echo "Installation cancelled."
    exit 0
fi

echo ""

# Check if running as root (optional, but warn)
if [[ $EUID -ne 0 ]]; then
    echo -e "${YELLOW}Note: Some commands require sudo. You may be prompted for your password.${NC}"
    echo ""
fi

# 1. Update package list
if ! $VERBOSE; then
    echo "Updating package list..."
fi
run_cmd "Update package list" sudo apt-get update -qq

# 2. Install dependencies
if ! $VERBOSE; then
    echo "Installing dependencies..."
fi
DEPS=(
    build-essential
    curl
    eject
    fceux
    pcsxr
    snes9x
    mgba-sdl
    genesis-plus-gx
    stella
    dosbox
)
run_cmd "Install dependencies" sudo apt-get install -y "${DEPS[@]}"

# 3. Install Rust if needed
if ! command -v rustc &> /dev/null; then
    if ! $VERBOSE; then
        echo "Installing Rust..."
    fi
    if $VERBOSE; then
        curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y
        local_status=$?
    else
        local output
        output=$(curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y 2>&1)
        local_status=$?
    fi
    
    if [ $local_status -ne 0 ]; then
        echo -e "${RED}✗ Failed to install Rust${NC}"
        if ! $VERBOSE; then
            echo -e "${RED}Error output:${NC}"
            echo "$output" | head -20
        fi
        exit 1
    fi
    export PATH="$HOME/.cargo/bin:$PATH"
    
    if ! $VERBOSE; then
        echo -e "${GREEN}✓ Rust installed${NC}"
    fi
else
    if ! $VERBOSE; then
        echo -e "${GREEN}✓ Rust already installed${NC}"
    fi
fi

# 4. Build with real progress bar
if ! $VERBOSE; then
    echo "Building Discadia..."
fi

# Create temp file for cargo output
BUILD_LOG=$(mktemp)
trap "rm -f $BUILD_LOG" EXIT

# Estimated total crates (ratatui + crossterm + chrono + ctrlc + their deps)
ESTIMATED_CRATES=350

if $VERBOSE; then
    cargo build --release
    BUILD_STATUS=$?
else
    # Run cargo in background, capture output
    cargo build --release > "$BUILD_LOG" 2>&1 &
    BUILD_PID=$!
    
    COMPILED=0
    FINISHED=false
    
    # Monitor build progress
    while kill -0 $BUILD_PID 2>/dev/null; do
        # Count "Compiling" lines in log
        CURRENT=$(grep -c "^   Compiling " "$BUILD_LOG" 2>/dev/null || echo 0)
        
        if [ "$CURRENT" != "$COMPILED" ]; then
            COMPILED=$CURRENT
        fi
        
        # Check if finished
        if grep -q "^    Finished " "$BUILD_LOG" 2>/dev/null; then
            FINISHED=true
            break
        fi
        
        # Check for errors
        if grep -q "^error" "$BUILD_LOG" 2>/dev/null; then
            break
        fi
        
        # Calculate progress (cap at 95% until finished)
        PROGRESS=$((COMPILED * 95 / ESTIMATED_CRATES))
        if [ $PROGRESS -gt 95 ]; then
            PROGRESS=95
        fi
        
        # Draw progress bar
        FILLED=$((PROGRESS / 5))
        EMPTY=$((20 - FILLED))
        BAR=$(printf '%0.s█' $(seq 1 $FILLED 2>/dev/null) 2>/dev/null || printf '%0.s#' $(seq 1 $FILLED 2>/dev/null))
        EMPTY_BAR=$(printf '%0.s░' $(seq 1 $EMPTY 2>/dev/null) 2>/dev/null || printf '%0.s-' $(seq 1 $EMPTY 2>/dev/null))
        
        printf "\r  [%s%s] %d%% (%d crates)" "$BAR" "$EMPTY_BAR" "$PROGRESS" "$COMPILED"
        
        sleep 0.5
    done
    
    # Wait for build to finish
    wait $BUILD_PID
    BUILD_STATUS=$?
    
    # Final progress
    if [ $BUILD_STATUS -eq 0 ]; then
        printf "\r  [████████████████████] 100%% (%d crates)          \n" "$COMPILED"
    fi
fi

# Check build result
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

if ! $VERBOSE; then
    echo -e "${GREEN}✓ Build complete${NC}"
fi

# 5. Install binary
if ! $VERBOSE; then
    echo "Installing binary..."
fi

# Check if binary exists
if [ ! -f "target/release/discadia" ]; then
    echo -e "${RED}✗ Binary not found: target/release/discadia${NC}"
    exit 1
fi

run_cmd "Install binary" sudo cp target/release/discadia /usr/local/bin/discadia
run_cmd "Set permissions" sudo chmod +x /usr/local/bin/discadia

# 6. Configure auto-login
if ! $VERBOSE; then
    echo "Configuring auto-login..."
fi
run_cmd "Set default target" sudo systemctl set-default multi-user.target
run_cmd "Create getty override dir" sudo mkdir -p /etc/systemd/system/getty@tty1.service.d

# Write override file
OVERRIDE_CONTENT="[Service]
ExecStart=
ExecStart=-/sbin/agetty --autologin $USER --noclear %I \$TERM
"

echo "$OVERRIDE_CONTENT" | run_cmd "Write getty override" sudo tee /etc/systemd/system/getty@tty1.service.d/override.conf > /dev/null

# 7. Auto-start (avoid duplicates)
if ! $VERBOSE; then
    echo "Setting up auto-start..."
fi

if [ -f "$HOME/.bash_profile" ]; then
    if grep -q "^sudo discadia$" "$HOME/.bash_profile" 2>/dev/null; then
        if $VERBOSE; then
            echo "Auto-start already configured"
        fi
    else
        echo "sudo discadia" >> "$HOME/.bash_profile"
        if $VERBOSE; then
            echo "Added auto-start to .bash_profile"
        fi
    fi
else
    echo "sudo discadia" > "$HOME/.bash_profile"
    if $VERBOSE; then
        echo "Created .bash_profile with auto-start"
    fi
fi

# Done
echo ""
echo "╔═══════════════════════════════════════╗"
echo "║          Installation Complete        ║"
echo "╚═══════════════════════════════════════╝"
echo ""
echo "Discadia will start automatically on next boot."
echo "To start manually: sudo discadia"
echo ""
echo "Reboot your Raspberry Pi to begin."
