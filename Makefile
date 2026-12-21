CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude
SRC     = $(wildcard src/*.c)
TARGET  = MusicManager.exe
TEST    = tests/test_suite.exe

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

test:
	$(CC) $(CFLAGS) $(filter-out src/main.c,$(SRC)) tests/test_suite.c -o $(TEST)
	./$(TEST)

clean:
	rm -f $(TARGET) $(TEST) data/*.tmp
