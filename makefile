.PHONY: build run clean

build:
	cmake -B build
	cmake --build build

run:
	cmake -B build
	cmake --build build
	./build/app

debug:
	cmake -B build -DCMAKE_BUILD_TYPE=Debug
	cmake --build build
	lldb ./build/app

clean:
	rm -rf build

