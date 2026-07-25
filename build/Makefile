# Compiler and flags
CC = gcc

CFLAGS = -Wall -Wextra -Wshadow -Wconversion -Wstrict-prototypes -Wundef -pedantic -Og -ggdb3
CFLAGS += $(CDBFLAGS)

LDFLAGS = -lraylib -lm
LDFLAGS += $(LDDBFLAGS)

TARGET = main
SRCDIR = ../src
SRCS = $(wildcard $(SRCDIR)/*.c)
OBJS = $(notdir $(SRCS:.c=.o))


all: $(TARGET)

# Link all object files into the final executable.
$(TARGET): $(OBJS)
	$(CC) $^ $(LDFLAGS) -o $@

# Compile each .c file from ../src/ into a .o file in current directory
%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up generated files
clean:
	rm -f $(OBJS) $(TARGET)

# Phony targets
.PHONY: all clean
