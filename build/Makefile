# Compiler and flags
CC = gcc
Mode = Release

# Get the operating system (Windows/Linux/Other)
ifeq ($(OS), Windows_NT)
  HOST_OS := Windows
  TARGET := pulp.exe
  RM := rm -rf
  $(info Building on windows)
else
  ifeq ($(shell uname -s), Linux)
    HOST_OS := Linux
    TARGET := pulp
    RM := rm -rf
    $(info Building on linux)
  else
    $(error Unsupported environment)
  endif
endif

C_RELEASE_FLAGS = -O3 -s -Wall -Wextra
C_DB_FLAGS = -Wall -Wextra -Wshadow -Wstrict-prototypes -Wundef -Og -ggdb3

ifeq ($(Mode), Release)
  C_FLAGS += $(C_RELEASE_FLAGS)
else
  C_FLAGS += $(C_DB_FLAGS)
endif

C_FLAGS += -Wno-conversion -Wno-sign-conversion
# Keep track of header dependencies so changing a header rebuilds affected .o files
C_FLAGS += -MMD -MP

ifeq ($(HOST_OS), Linux)
  C_FLAGS  += -I../vendor/raylib/linux/include
  LD_FLAGS := ../vendor/raylib/linux/lib/libraylib.a -lX11 -ldl -lGL -lm -lpthread
  ifneq ($(Mode), Release)
    C_FLAGS  += -fsanitize=address,undefined
    LD_FLAGS += -fsanitize=address,undefined
  endif
else ifeq ($(HOST_OS), Windows)
  C_FLAGS  += -I../vendor/raylib/windows/include
  LD_FLAGS := ../vendor/raylib/windows/lib/libraylib.a -lopengl32 -lgdi32 -lwinmm
endif

SRCDIR = ../src
SRCS = $(wildcard $(SRCDIR)/*.c)
OBJS = $(notdir $(SRCS:.c=.o))
DEPS = $(OBJS:.o=.d)

all: $(TARGET)

# Link all object files into the final executable
$(TARGET): $(OBJS)
	$(CC) $^ $(LD_FLAGS) -o $@

# Compile each .c file from ../src/ into a .o file in current directory
%.o: $(SRCDIR)/%.c
	$(CC) $(C_FLAGS) -c $< -o $@

# Clean up generated files
clean:
	$(RM) $(OBJS) $(DEPS) $(TARGET)
run:
	MANGOHUD_DLSYM=1 MANGOHUD_CONFIG=full mangohud ./$(TARGET)
# Phony targets
.PHONY: all clean run

-include $(DEPS)
