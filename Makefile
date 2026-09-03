.PHONY: build run test clean docker fmt

build:
	cmake -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j

run: build
	./build/jarbris

test: build
	cd build && ctest --output-on-failure

fmt:
	find src include tests -type f \( -name '*.c' -o -name '*.h' \) | xargs clang-format -i

docker:
	docker compose run --rm jarbris bash

clean:
	rm -rf build
