#!/bin/bash
set -e  # detiene el script si hay un error

# Variables
BUILD_DIR="build"
BIN_DIR="bin"
PY_FILE="../multimedias/dbus-test.py"  # ajusta el nombre
PY_DEST="$BIN_DIR/dbus-test.py"

# 1️⃣ Crear carpeta build si no existe
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

echo -e "\n_______________________________________"
ls -1
echo -e "\n_______________________________________"

# 2️⃣ Generar Makefile con CMake
cmake ..

# 3️⃣ Compilar todos los ejecutables
make

# 4️⃣ Crear carpeta bin si no existe
mkdir -p "$BIN_DIR"

# 5️⃣ Copiar el script .py a la carpeta de binarios
cp "$PY_FILE" "$PY_DEST"

echo "✅ Compilación terminada y $PY_FILE copiado a $BIN_DIR"
