.PHONY: all configure build test run examples clean install

all: build

configure:
	cmake --preset debug

build: configure
	cmake --build --preset debug

test: build
	ctest --preset debug

run: build
	./build/debug/example_basic_build

examples: build

install:
	cmake --install build/debug

clean:
	cmake -E rm -rf build
