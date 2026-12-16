CC = gcc
CFLAGS = -Wall -Wextra -std=c11
TARGET = bluffmaster

all:
	$(CC) $(CFLAGS) src/main.c src/game.c -o $(TARGET)

run: all
	./$(TARGET)

clean:
	rm -f $(TARGET) test_game

test_game: tests/test_game.c src/main.c src/game.c src/game.h
	$(CC) $(CFLAGS) -Werror tests/test_game.c src/game.c -o test_game

test: test_game
	./test_game

.PHONY: all run clean test