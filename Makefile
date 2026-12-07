CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2 -I./src $(shell pkg-config --cflags sdl2 SDL2_ttf)
LDFLAGS = $(shell pkg-config --libs sdl2 SDL2_ttf) -lcjson -lm

SRCS = src/main.c src/ui.c src/utils.c src/library.c
OBJS = $(SRCS:.c=.o)
TARGET = discadia

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean