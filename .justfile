generate:
    cmake -S . -B build

build:
    cmake --build build

run file *QUERY: build
    ./build/tq "{{file}}" "{{QUERY}}"