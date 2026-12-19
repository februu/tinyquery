generate:
    cmake -S . -B build

build:
    cmake --build build

run *QUERY: build
    ./build/tq "{{QUERY}}"