CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2 -I./src
LDFLAGS = -lSDL2 -lSDL2_ttf -lcjson -lm

SRCS = src/main.c src/ui.c src/utils.c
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