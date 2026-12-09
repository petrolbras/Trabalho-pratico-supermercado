BUILD_DIR ?= build
BUILD_TYPE ?= Release
CMAKE ?= cmake

.PHONY: all build run clean

all: build

build:
	$(CMAKE) -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)
	$(CMAKE) --build $(BUILD_DIR) --config $(BUILD_TYPE)

run: build
	./$(BUILD_DIR)/bin/supermercado

clean:
	$(CMAKE) -E rm -rf $(BUILD_DIR)
