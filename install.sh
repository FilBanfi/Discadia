#!/bin/bash

# Discadia Installer

VERBOSE=false
if [[ "$1" == "-v" ]]; then
    VERBOSE=true
fi

# Confirm installation
read -p "Install Discadia? [y/N] " confirm
if [[ ! "$confirm" =~ ^[Yy]$ ]]; then
    echo "Installation cancelled."
    exit 0
fi

run_cmd() {
    if $VERBOSE; then
        "$@"
    else
        "$@" > /dev/null 2>&1
    fi
}

echo "Installing Discadia..."

# Update package list
if ! $VERBOSE; then
    echo "Updating package list..."
fi
run_cmd sudo apt update

# Install dependencies
if ! $VERBOSE; then
    echo "Installing dependencies..."
fi
run_cmd sudo apt install -y \
    build-essential \
    curl \
    eject \
    fceux \
    pcsxr \
    snes9x \
    mgba-sdl \
    genesis-plus-gx \
    stella \
    dosbox

# Install Rust if needed (show output to catch errors)
if ! command -v rustc &> /dev/null; then
    if ! $VERBOSE; then
        echo "Installing Rust..."
    fi
    curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y
    export PATH="$HOME/.cargo/bin:$PATH"
fi

# Build with spinner
if ! $VERBOSE; then
    echo "Building Discadia..."
fi

if $VERBOSE; then
    cargo build --release
else
    cargo build --release > /dev/null 2>&1 &
    BUILD_PID=$!
    SPINNER='|/-\'
    i=0
    while kill -0 $BUILD_PID 2>/dev/null; do
        printf "\r[%c] Building..." "${SPINNER:$i:1}"
        i=$(( (i + 1) % 4 ))
        sleep 0.2
    done
    wait $BUILD_PID
    printf "\r[✓] Build complete\n"
fi

# Install binary
if ! $VERBOSE; then
    echo "Installing binary..."
fi
run_cmd sudo cp target/release/discadia /usr/local/bin/discadia

# Configure auto-login
if ! $VERBOSE; then
    echo "Configuring auto-login..."
fi
run_cmd sudo systemctl set-default multi-user.target
run_cmd sudo mkdir -p /etc/systemd/system/getty@tty1.service.d
run_cmd sudo tee /etc/systemd/system/getty@tty1.service.d/override.conf > /dev/null << 'EOF'
[Service]
ExecStart=
ExecStart=-/sbin/agetty --autologin $USER --noclear %I $TERM
EOF

# Auto-start with sudo (avoid duplicates)
if ! $VERBOSE; then
    echo "Setting up auto-start..."
fi
grep -q "^sudo discadia$" ~/.bash_profile 2>/dev/null || echo "sudo discadia" >> ~/.bash_profile

if ! $VERBOSE; then
    echo ""
    echo "Installation complete!"
    echo "Reboot your Raspberry Pi to start Discadia automatically."
fi
