#!/usr/bin/env bash
set -euo pipefail

# =========================
# Station-UI Unified Build
# Clang / LLVM only
# =========================

has_cmd() {
    command -v "$1" >/dev/null 2>&1
}

os_name() {
    uname -s
}

arch_name() {
    uname -m
}

# -------------------------
# macOS
# -------------------------

ensure_brew() {
    if has_cmd brew; then
        echo "Homebrew found."
        return
    fi

    echo "Homebrew not found. Installing..."
    NONINTERACTIVE=1 /bin/bash -c \
        "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

    if [[ -f /opt/homebrew/bin/brew ]]; then
        eval "$(/opt/homebrew/bin/brew shellenv)"
    elif [[ -f /usr/local/bin/brew ]]; then
        eval "$(/usr/local/bin/brew shellenv)"
    fi
}

install_macos_deps() {
    ensure_brew

    echo "Installing LLVM + tools via Homebrew..."
    brew update
    brew install \
        llvm \
        cmake \
        ninja \
        git

    echo "Ensuring Xcode Command Line Tools..."
    xcode-select --install 2>/dev/null || true

    export LLVM_ROOT="$(brew --prefix llvm)"
    export PATH="$LLVM_ROOT/bin:$PATH"

    # Locate macOS SDK
    export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"

    if [[ ! -d "$SDKROOT" ]]; then
        echo "ERROR: macOS SDK not found"
        exit 1
    fi

    echo "Using macOS SDK: $SDKROOT"

    apply_macos_llvm_hash_fix
}

apply_macos_llvm_hash_fix() {
    echo
    read -p "Apply temporary libc++ __hash_memory workaround? [y/N] " choice
    case "$choice" in
        y|Y)
            ;;
        *)
            echo "Skipping libc++ patch."
            return
            ;;
    esac

    local hash_file="$LLVM_ROOT/include/c++/v1/__functional/hash.h"

    if [[ ! -f "$hash_file" ]]; then
        echo "Could not locate hash.h at:"
        echo "$hash_file"
        return
    fi

    if grep -q "_LIBCPP_AVAILABILITY_HAS_HASH_MEMORY & 0" "$hash_file"; then
        echo "Patch already applied."
        return
    fi

    echo "Applying patch to:"
    echo "$hash_file"

    cp "$hash_file" "${hash_file}.backup"

    sed -i '' \
        's/#if _LIBCPP_AVAILABILITY_HAS_HASH_MEMORY/#if _LIBCPP_AVAILABILITY_HAS_HASH_MEMORY \& 0/' \
        "$hash_file"

    echo "Patch applied successfully."
    echo "Backup saved as ${hash_file}.backup"
}

# -------------------------
# Linux
# -------------------------

detect_linux_pm() {
    if has_cmd apt; then echo "apt"
    elif has_cmd dnf; then echo "dnf"
    elif has_cmd pacman; then echo "pacman"
    elif has_cmd zypper; then echo "zypper"
    else echo "unsupported"
    fi
}

install_linux_deps() {
    local pm="$1"

    echo "Using package manager: $pm"

    case "$pm" in
        apt)
            sudo apt update
            sudo apt install -y \
                clang \
                lld \
                llvm \
                llvm-20-tools \
                cmake \
                ninja-build \
                git \
                build-essential
            ;;
        dnf)
            sudo dnf install -y \
                clang \
                lld \
                llvm \
                llvm-tools-extra \
                cmake \
                ninja \
                git \
                gcc-c++ \
                make
            ;;
        pacman)
            sudo pacman -Sy --noconfirm \
                clang \
                lld \
                llvm \
                cmake \
                ninja \
                git \
                base-devel
            ;;
        zypper)
            sudo zypper refresh
            sudo zypper install -y \
                clang \
                lld \
                llvm \
                llvm-tools \
                cmake \
                ninja \
                git \
                gcc-c++
            ;;
        apk)
            sudo apk update
            sudo apk add \
                clang \
                lld \
                llvm \
                llvm-dev \
                cmake \
                ninja \
                git \
                build-base
            ;;
        *)
            echo "Unsupported Linux package manager."
            exit 1
            ;;
    esac
}

# -------------------------
# Shared
# -------------------------

ensure_dependencies() {
    case "$(os_name)" in
        Darwin)
            echo "Detected macOS"
            install_macos_deps
            ;;
        Linux)
            echo "Detected Linux"
            local pm
            pm=$(detect_linux_pm)
            if [[ "$pm" == "unsupported" ]]; then
                echo "No supported Linux package manager found."
                exit 1
            fi
            install_linux_deps "$pm"
            ;;
        *)
            echo "Unsupported OS: $(os_name)"
            exit 1
            ;;
    esac
}

update_submodules() {
    echo "Updating git submodules..."
    git submodule update --init --recursive
}

build() {
    local os
    os="$(os_name | tr '[:upper:]' '[:lower:]')"
    local arch
    arch="$(arch_name)"

    local build_dir="build-${os}-${arch}"

    echo "Building for $os ($arch) using Clang"
    echo "Build directory: $build_dir"

    CMAKE_ARGS=(
        -G Ninja
        -DCMAKE_BUILD_TYPE=Release
        -DCMAKE_C_COMPILER=clang
        -DCMAKE_CXX_COMPILER=clang++
        -DCMAKE_CXX_SCAN_FOR_MODULES=OFF
    )

    if [[ "$os" == "Darwin" ]]; then
        CMAKE_ARGS+=("-DCMAKE_OSX_SYSROOT=$SDKROOT")
    fi

    cmake -S . -B "$build_dir" "${CMAKE_ARGS[@]}"

    cmake --build "$build_dir"
}

# =========================
# Main
# =========================

ensure_dependencies
update_submodules
build

echo
echo "Build completed successfully."