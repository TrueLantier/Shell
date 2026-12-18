
CC = gcc

CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g -D_POSIX_C_SOURCE=200809L

SRC = $(wildcard src/*.c)

TARGET = build/angel-shell

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) -Isrc $(SRC) -o $(TARGET)

run: all
	./$(TARGET)

clean:
	rm -rf build

.PHONY: all run clean
