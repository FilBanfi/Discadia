#!/bin/bash

# Discadia TUI Installer

VERBOSE=false
if [[ "$1" == "-v" ]]; then
    VERBOSE=true
fi

# Conferma installazione
read -p "Install Discadia? [y/N] " confirm
if [[ ! "$confirm" =~ ^[Yy]$ ]]; then
    echo "Installation cancelled."
    exit 0
fi

# Helper per eseguire comandi
run_cmd() {
    if $VERBOSE; then
        "$@"
    else
        "$@" > /dev/null 2>&1
    fi
}

echo "Installing Discadia..."

# Aggiorna sistema
if ! $VERBOSE; then
    echo "Updating system..."
fi
run_cmd sudo apt update
run_cmd sudo apt upgrade -y

# Installa dipendenze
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

# Installa Rust se necessario
if ! command -v rustc &> /dev/null; then
    if ! $VERBOSE; then
        echo "Installing Rust..."
    fi
    if $VERBOSE; then
        curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y
    else
        curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y > /dev/null 2>&1
    fi
    source $HOME/.cargo/env
fi

# Compilazione con barra di progresso
if ! $VERBOSE; then
    echo "Building Discadia..."
fi

if $VERBOSE; then
    cargo build --release
else
    # Compila in background
    cargo build --release > /dev/null 2>&1 &
    BUILD_PID=$!
    
    # Barra di progresso animata
    while kill -0 $BUILD_PID 2>/dev/null; do
        for i in {1..20}; do
            printf "\r[%-20s] %d%%" "$(printf '=%.0s' $(seq 1 $i))" $((i*5))
            sleep 0.1
        done
    done
    wait $BUILD_PID
    printf "\r[====================] 100%%\n"
fi

# Installa binario
if ! $VERBOSE; then
    echo "Installing binary..."
fi
run_cmd sudo cp target/release/discadia-tui /usr/local/bin/discadia

# Configura auto-login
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

# Auto-start
if ! $VERBOSE; then
    echo "Setting up auto-start..."
fi
run_cmd bash -c "echo 'discadia' >> ~/.bash_profile"

if ! $VERBOSE; then
    echo ""
    echo "Installation complete!"
    echo "Reboot your Raspberry Pi to start Discadia automatically."
fi
