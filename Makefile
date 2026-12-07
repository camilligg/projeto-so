CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -pthread -I..
TARGET = test_semaforos

.PHONY: all test clean

all: $(TARGET)

$(TARGET): test_semaforos.c ../semaforos.c ../game.h
	$(CC) $(CFLAGS) test_semaforos.c ../semaforos.c -o $(TARGET)

test: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
