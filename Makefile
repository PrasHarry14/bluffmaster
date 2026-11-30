
CC = gcc
CFLAGS = -Wall -Wextra -std=c11
TARGET = bluffmaster

all:
	$(CC) $(CFLAGS) src/main.c -o $(TARGET)

run: all
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all run clean
.PHONY: test

test_game: tests/test_game.c src/main.c
	gcc -Wall -Wextra -Werror -std=c11 tests/test_game.c -o test_game

test: test_game
	./test_game