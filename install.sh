#!/bin/bash

set -e
echo "¡Bienvenido al instalador de Stardew Valley!"

echo "Instalando dependencias..."
sudo apt-get update
sudo apt-get install -y \
    build-essential cmake git pkg-config \
    qt6-base-dev qt6-multimedia-dev \
    nlohmann-json3-dev \
    libopus-dev libopusfile-dev libxmp-dev libfluidsynth-dev fluidsynth \
    libwavpack1 libwavpack-dev wavpack libfreetype-dev \
    libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxss-dev \
    libxkbcommon-dev libwayland-dev libasound2-dev libpulse-dev \
    libgl1-mesa-dev libegl1-mesa-dev libdrm-dev libgbm-dev libudev-dev libdbus-1-dev

echo "Compilando..."
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release

echo "Corriendo tests..."
./build-release/taller_tests

echo "Copiando datos y configuracion..."
cmake --install build-release --prefix "$HOME/.local"

echo "Instalado. Binarios en ~/.local/bin."
echo "¡Que disfrutes tu aventura!"
