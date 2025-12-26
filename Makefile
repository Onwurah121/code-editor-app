# Code Editor - Makefile
# Compiles using MinGW-w64 (GCC for Windows)

CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c99
LDFLAGS = -lgdi32 -luser32 -lcomdlg32 -mwindows

# Source files
SRCS = main.c editor.c buffer.c cursor.c lexer.c search.c file_io.c
OBJS = $(SRCS:.c=.o)
TARGET = editor.exe

# Default target
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

# Compile source files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	del /Q *.o $(TARGET) 2>nul || true

# Debug build
debug: CFLAGS += -g -DDEBUG
debug: $(TARGET)

.PHONY: all clean debug
