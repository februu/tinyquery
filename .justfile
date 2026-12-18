generate:
    cmake -S . -B build

build:
    cmake --build build

run: build
    ./build/tq