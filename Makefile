CC = gcc
CFLAGS = -Wall -Wextra -Werror -I./include -Wno-format-truncation
NASM = nasm
NASMFLAGS = -f elf64
LDFLAGS = -lncurses -lconfig
TARGET = myfm

SRCS = src/main.c src/init.c src/interface.c src/navigation.c src/file_ops.c
OBJS = $(patsubst src/%.c, build/%.o, $(SRCS))
ASM_OBJ = build/copy_asm.o

all: prepare $(TARGET)

prepare:
		mkdir -p build

$(TARGET): $(OBJS) $(ASM_OBJ)
		$(CC) $^ -o $@ $(LDFLAGS)

build/%.o: src/%.c
		$(CC) $(CFLAGS) -c $< -o $@

build/copy_asm.o: src/copy_asm.asm
		$(NASM) $(NASMFLAGS) $< -o $@

clean:
		rm -f build/*.o $(TARGET)

run: $(TARGET)
		./$(TARGET)

.PHONY: all clean prepare run