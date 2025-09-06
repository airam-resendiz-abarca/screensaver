cmake_minimum_required(VERSION 3.10)
project(ProyectoMulti CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -O2")

# Carpeta donde se guardarán TODOS los ejecutables
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Encontrar DBus con pkg-config
find_package(PkgConfig REQUIRED)
pkg_check_modules(DBUS REQUIRED dbus-1)

include_directories(${DBUS_INCLUDE_DIRS})
link_directories(${DBUS_LIBRARY_DIRS})

# Agregar subdirectorios de cada programa
add_subdirectory(Key_Recognition)
add_subdirectory(main)
