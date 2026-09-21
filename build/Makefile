# Compiler and flags
CC = gcc
CRELEASEFLAGS= -O3 -s -Wall -Wextira -D_FORTIFY_SOURCE=2 -fstack-protector-strong -fPIE -pie -Wl,-z,relro,-z,now   
CDBFLAGS = -Wall -Wextra -Wshadow -Wconversion -Wstrict-prototypes -Wundef -Og -ggdb3 -I../vendor/raylib/include/
#CFLAGS += $(CRELEASEFLAGS)
CFLAGS += $(CDBFLAGS)
LDFLAGS = ../vendor/raylib/lib/libraylib.a -lm -ldl -lpthread -lX11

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
