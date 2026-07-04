# Compile and debug settings
CC = gcc
CFLAGS = -W -Wall -g -fsanitize=address -O1
LDFLAGS = -fsanitize=address

# Final executeable file name
TARGET = testlib

# Source files to be compiled
SOURCES = main.c \
       command.c \
       data_manager.c \
       list_item.c \
       bitmap.c \
       hash.c \
       list.c \
       debug.c \
       hex_dump.c

# Convert source files into object files
OBJECTS = $(SOURCES:.c=.o)

# Header files
HEADERS = command.h data_manager.h list_item.h list.h hash.h bitmap.h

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