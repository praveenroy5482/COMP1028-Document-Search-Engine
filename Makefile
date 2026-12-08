CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -Iinclude
SRCS = src/main.c src/loader.c src/tokenizer.c src/index.c src/query.c src/storage.c src/benchmark.c src/ui.c
TARGET = search_engine.exe

all: $(TARGET)

$(TARGET): $(SRCS) include/search_engine.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) -lm

clean:
	rm -f $(TARGET)
