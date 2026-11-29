#!/usr/bin/env bash
set -euo pipefail

NAME="stardew_valley"
SOURCE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SOURCE_DIR/build-install"
BIN_DIR="$HOME/.local/bin"
DATA_DIR="$HOME/.local/share/$NAME"
LIB_DIR="$HOME/.local/lib/$NAME"
CONFIG_DIR="$HOME/.config/$NAME"
BINARIES=("taller_server" "taller_cliente" "editor/taller_editor")

DEPENDENCIES=(
    build-essential cmake git pkg-config
    qt6-base-dev libgl-dev libopengl-dev
    libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxinerama-dev libxss-dev
    libxfixes-dev libxkbcommon-dev libwayland-dev wayland-protocols libegl-dev libdrm-dev
    libgbm-dev libasound2-dev libpulse-dev libudev-dev libdbus-1-dev
    libfreetype-dev zlib1g-dev
)

usage() {
    echo "Uso: $0 [--sin-dependencias]"
    echo "  --sin-dependencias  no instala paquetes con apt (si ya estan instalados)"
}

install_dependencies() {
    echo "==> Instalando dependencias (pide la clave de sudo)"
    sudo apt-get update
    sudo apt-get install -y "${DEPENDENCIES[@]}"
}

build() {
    echo "==> Compilando en $BUILD_DIR (sin tests)"
    cmake -S "$SOURCE_DIR" -B "$BUILD_DIR" \
        -DCMAKE_BUILD_TYPE=Release \
        -DTALLER_TESTS=OFF \
        -DTALLER_DATA_DIR="$DATA_DIR" \
        -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON \
        -DCMAKE_INSTALL_RPATH="\$ORIGIN/../lib/$NAME;\$ORIGIN"
    cmake --build "$BUILD_DIR" -j"$(nproc)"
}

install_binaries() {
    echo "==> Copiando binarios a $BIN_DIR"
    mkdir -p "$BIN_DIR"
    for binary in "${BINARIES[@]}"; do
        install -m 755 "$BUILD_DIR/$binary" "$BIN_DIR/"
    done
}

install_libraries() {
    echo "==> Copiando librerias de SDL a $LIB_DIR"
    rm -rf "$LIB_DIR"
    mkdir -p "$LIB_DIR"
    find "$BUILD_DIR/_deps" -name "lib*.so*" \( -type f -o -type l \) -exec cp -a {} "$LIB_DIR/" \;
}

install_data() {
    echo "==> Copiando assets y mapas a $DATA_DIR"
    mkdir -p "$DATA_DIR/maps" "$DATA_DIR/saves"
    rm -rf "$DATA_DIR/assets"
    cp -r "$SOURCE_DIR/assets" "$DATA_DIR/"
    cp -r "$SOURCE_DIR/maps/." "$DATA_DIR/maps/"
}

install_config() {
    mkdir -p "$CONFIG_DIR"
    if [ -f "$CONFIG_DIR/server.toml" ]; then
        echo "==> Ya hay una configuracion en $CONFIG_DIR/server.toml: no se reemplaza"
    else
        echo "==> Copiando la configuracion a $CONFIG_DIR"
        cp "$SOURCE_DIR/config/server.toml" "$CONFIG_DIR/"
    fi
}

main() {
    local skip_dependencies=false
    for argument in "$@"; do
        case "$argument" in
            --sin-dependencias) skip_dependencies=true ;;
            -h | --help) usage; exit 0 ;;
            *) usage; exit 1 ;;
        esac
    done

    if [ "$skip_dependencies" = false ]; then
        install_dependencies
    fi
    build
    install_binaries
    install_libraries
    install_data
    install_config

    echo
    echo "Listo. Los programas quedaron en $BIN_DIR:"
    echo "  taller_server <puerto>   taller_cliente   taller_editor"
    if [[ ":$PATH:" != *":$BIN_DIR:"* ]]; then
        echo "Ojo: $BIN_DIR no esta en el PATH. Cerra y abri la sesion, o agrega a ~/.bashrc:"
        echo "  export PATH=\"\$HOME/.local/bin:\$PATH\""
    fi
}

main "$@"
