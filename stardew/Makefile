.PHONY: all build clean run-tests run-editor run-client run-server

build:
	mkdir -p build/
	cmake -S . -B ./build -DCMAKE_BUILD_TYPE=Debug -DTALLER_MAKE_WARNINGS_AS_ERRORS=OFF $(EXTRA_GENERATE)
	cmake --build build/ -j 4 $(EXTRA_COMPILE)

run-client: build
		@./build/taller_cliente
run-server: build
		@./build/taller_server
run-editor: build
		@./build/editor/taller_editor
run-tests: build
		@./build/tests/taller_tests

all: clean build run-tests

clean:
		rm -Rf build/
