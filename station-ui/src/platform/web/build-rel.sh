#!/usr/bin/env bash

echo "Building for web..."
echo "Checking for a package manager"
# Check for apt-get
if command -v apt-get &> /dev/null; then
    echo "apt-get is available."
    APT_CMD="sudo apt-get"
elif command -v apt &> /dev/null; then
    echo "apt is available."
    APT_CMD="sudo apt"
elif command -v brew &> /dev/null; then
    echo "brew is available."
    APT_CMD="brew"
else
    echo "Neither apt, brew nor apt-get found."
fi

# Check for git
echo "Checking for git"
if command -v git &> /dev/null; then
  echo "git is installed."
else
  $APT_CMD install git
fi

# Check for git
echo "Checking for cmake"
if command -v cmake &> /dev/null; then
  echo "cmake is installed."
else
  $APT_CMD install cmake
fi

# Check for emcmake
echo "Checking for emcmake"
if command -v emcmake &> /dev/null; then
  echo "emcmake is installed."
else
  pushd ~ || (echo "Failed to pushd to ~ for installing emscripten" && exit)
  git clone https://github.com/emscripten-core/emsdk.git
  cd emsdk || (echo "Failed to clone emsdk" && exit)
  git pull
  ./emsdk install latest
  ./emsdk activate latest
  source ./emsdk_env.sh
  popd
fi

echo "Tools available, building..."

mkdir build-rel
cd build-rel
emcmake cmake ../../../../ -DCPPTRACE_UNWIND_WITH_NOTHING=1 -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release --target DashboardApp --parallel 16
