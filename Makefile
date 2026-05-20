.PHONY: build run clean

build:
	cmake -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build -j$(nproc)

run: build
	./build/sipcolon3

clean:
	rm -rf build