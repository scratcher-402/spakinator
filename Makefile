CC = gcc
CFLAGS = -g -fsanitize=address,leak,undefined -std=c99 -Wall -Wextra -D_GNU_SOURCE
SRCS = $(wildcard *.c)
TARGET = akinator
SPDEBUG_H = lib/sptree/lib/spdebug2/spdebug.h
STACK_SPDEBUG_H = lib/spstack/lib/spdebug2/spdebug.h

.PHONY = all clean

all: $(TARGET)

$(TARGET): $(SRCS) $(SPDEBUG_H) $(STACK_SPDEBUG_H)
	$(CC) $(CFLAGS) -o $@ $^

$(SPDEBUG_H):
	cd lib/sptree/lib/spdebug2 && bash build.sh

$(STACK_SPDEBUG_H): $(SPDEBUG_H)
	echo '#include "../../../../$(SPDEBUG_H)"' > $@

clean:
	rm -rf $(TARGET)
	rm -rf $(SPDEBUG_H)
	rm -rf $(STACK_SPDEBUG_H)
