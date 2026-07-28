CC ?= riscv64-linux-gnu-gcc
QEMU ?= qemu-riscv64

CFLAGS := -O2 -Wall -Wextra -std=c11 -march=rv64gc -mabi=lp64d -static
TARGET := test_find_victim

.PHONY: all test clean

all: $(TARGET)

$(TARGET): find_victim.S test_find_victim.c
	$(CC) $(CFLAGS) -o $@ $^

test: $(TARGET)
	$(QEMU) ./$(TARGET)

clean:
	rm -f $(TARGET)
