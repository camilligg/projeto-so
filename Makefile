CC      = gcc
CFLAGS  = -Wall -Wextra -std=gnu11 -pthread
LDFLAGS = -pthread

TARGET  = corrida
SRCS    = main.c threads.c semaforos.c jogo.c interface.c
OBJS    = $(SRCS:.c=.o)

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)

%.o: %.c game.h
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)
