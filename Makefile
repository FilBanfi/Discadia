# Discadia - retro launcher (C11 + SDL2)
#
# Useful targets:
#   make            build the binary (./discadia)
#   make DEBUG=1    build with -g -O0 and no NDEBUG
#   make run        build and run (dev data dir ./data is used automatically)
#   make test       build and run the unit-test binary
#   make clean      remove objects and binaries
#   make install    install binary to /usr/local/bin and data to /etc/discadia

CC ?= gcc
BASE_CFLAGS = -std=c11 -Wall -Wextra -I./src -I./third_party -D_GNU_SOURCE -D_POSIX_C_SOURCE=200809L
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 SDL2_image SDL2_ttf SDL2_mixer 2>/dev/null || echo -I/usr/include/SDL2)
SDL_LIBS   := $(shell pkg-config --libs sdl2 SDL2_image SDL2_ttf SDL2_mixer 2>/dev/null || echo -lSDL2 -lSDL2_image -lSDL2_ttf -lSDL2_mixer)

ifeq ($(DEBUG),1)
BASE_CFLAGS += -g -O0 -DDISCADIA_DEBUG_BUILD
else
BASE_CFLAGS += -O2
endif

CFLAGS = $(BASE_CFLAGS) $(SDL_CFLAGS)
LDLIBS = $(SDL_LIBS) -lm

TARGET = discadia
TEST_TARGET = discadia_tests

CORE_SRCS = $(filter-out src/main.c,$(shell find src -type f -name "*.c" | grep -v "tests/"))
THIRD_PARTY_SRCS = third_party/cJSON.c
APP_SRCS = src/main.c $(CORE_SRCS) $(THIRD_PARTY_SRCS)
TEST_SRCS = tests/test_main.c $(CORE_SRCS)

APP_OBJS = $(APP_SRCS:.c=.o)
TEST_OBJS = $(TEST_SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(APP_OBJS)
	$(CC) $(APP_OBJS) -o $@ $(LDLIBS)

$(TEST_TARGET): $(TEST_OBJS)
	$(CC) $(TEST_OBJS) -o $@ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	DISCADIA_DATA_DIR=$(CURDIR)/data ./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(APP_OBJS) $(TEST_OBJS) $(TARGET) $(TEST_TARGET)

install: $(TARGET)
	install -d $(DESTDIR)/usr/local/bin
	install -m 755 $(TARGET) $(DESTDIR)/usr/local/bin/discadia
	install -d $(DESTDIR)/etc/discadia
	cp -r data/. $(DESTDIR)/etc/discadia/

.PHONY: all run test clean install
