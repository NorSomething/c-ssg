CC = gcc
CFLAGS = -Wall -Wextra
APP_SOURCES = $(filter-out ./src/tests.c,$(wildcard ./src/*.c))

all: build

c-ssg: $(APP_SOURCES)
	$(CC) $(CFLAGS) $(APP_SOURCES) -o c-ssg

test:
	$(CC) $(CFLAGS) ./src/*.c -o test
	./test

build: c-ssg
	mkdir -p htmlfiles
	./c-ssg
	cp -r cssfiles htmlfiles/
	cp -r site-imgs htmlfiles/

run: build

clean:
	rm -f c-ssg
	rm -rf htmlfiles
	rm -f test

.PHONY: all build run clean test
