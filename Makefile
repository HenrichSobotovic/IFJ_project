CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -g
TARGET = ifj26
SRC = $(wildcard src/*.c)

.PHONY: all build check build-check format clean

all: build

build: $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

check:
	clang-format --dry-run --Werror src/*.c

build-check: check build

format:
	clang-format -i src/*.c

clean:
	rm -f $(TARGET)