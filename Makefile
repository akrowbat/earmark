# Convenience Makefile that delegates to CMake
.PHONY: all build install clean

all: build

build:
	cmake -S . -B build
	cmake --build build -j

install: build
	cmake --install build --prefix /usr/local

clean:
	rm -rf build
