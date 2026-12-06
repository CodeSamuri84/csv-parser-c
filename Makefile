.PHONY: configure build run test clean

configure:
	cmake --preset debug

build: configure
	cmake --build --preset debug

run: build
	./build/debug/csv_example

test: build
	ctest --preset debug

clean:
	cmake -E rm -rf build
