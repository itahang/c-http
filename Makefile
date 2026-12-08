# Makefile: thin wrapper around CMake, optimized (Release) build

BUILD_DIR := build

.PHONY: all run clean rebuild

all:
	cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Release
	cmake --build $(BUILD_DIR) -j

run: all
	./$(BUILD_DIR)/server

clean:
	rm -rf $(BUILD_DIR)

rebuild: clean all