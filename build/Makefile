# Compiler and flags
CC = gcc
CRELEASEFLAGS= -O3 -s -Wall -Wextra
CDBFLAGS = -Wall -Wextra -Wshadow -Wstrict-prototypes -I../vendor/raylib/include/ -Wundef -Og -ggdb3 -fsanitize=address,undefined
#CFLAGS += $(CRELEASEFLAGS)
CFLAGS += $(CDBFLAGS)
CFLAGS += -Wno-conversion -Wno-sign-conversion
LDFLAGS = -fsanitize=address,undefined ../vendor/raylib/lib/libraylib.a -lX11 -ldl -lGL -lm

TARGET = main
TEST_TARGET = test_editor
SRCDIR = ../src
SRCS = $(wildcard $(SRCDIR)/*.c)
OBJS = $(notdir $(SRCS:.c=.o))
TEST_OBJS = $(filter-out main.o,$(OBJS))


all: $(TARGET)

# Link all object files into the final executable.
$(TARGET): $(OBJS)
	$(CC) $^ $(LDFLAGS) -o $@
# Compile each .c file from ../src/ into a .o file in current directory
%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up generated files
clean:
	rm -f $(OBJS) $(TARGET) $(TEST_TARGET)

# Phony targets
.PHONY: all clean test
