CC = gcc
CFLAGS = -Wall -Wextra -pthread -Iinclude -MMD -MP
SRC = $(wildcard src/*.c)
OBJ = $(SRC:src/%.c=build/%.o)
BIN = obligatorio

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	mkdir -p build

clean:
	rm -rf build $(BIN)

-include $(OBJ:.o=.d)

.PHONY: all clean
