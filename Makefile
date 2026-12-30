CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Werror -O2 -Isrc
SRC      = src/ring_buffer.c src/sensors.c src/mock_hal.c \
           src/freertos_shim.c src/sensor_hub.c
TEST_BIN = build/test_sensor_hub

.PHONY: all test clean

all: $(TEST_BIN)

$(TEST_BIN): $(SRC) tests/test_sensor_hub.c \
             src/ring_buffer.h src/hal.h src/sensors.h src/mock_hal.h \
             src/freertos_shim.h src/sensor_hub.h
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) tests/test_sensor_hub.c -o $(TEST_BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf build
