#!/bin/bash
cd "$(dirname "$0")"
mkdir -p build
g++ -std=c++17 src/disk.cpp src/physics.cpp -o build/blackhole $(pkg-config --cflags --libs glfw3 glew) && ./build/blackhole
