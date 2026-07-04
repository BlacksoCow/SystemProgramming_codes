# Compile and debug settings
CC = gcc
CFLAGS = -W -Wall -g -fsanitize=address -O1
LDFLAGS = -lpthread

# Final executeable file name
TARGET = myshell

# Source files to be compiled
SOURCES = myshell.c csapp.c

# Convert source files into object files
OBJECTS = $(SOURCES:.c=.o)

# Header files
HEADERS = myshell.h csapp.h

all: $(TARGET)

# Create executeable file
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Complie rule
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# clean
clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all clean