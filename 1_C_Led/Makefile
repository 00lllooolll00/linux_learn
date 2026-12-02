PREFIX ?= arm-linux-gnueabihf
CC := $(PREFIX)-gcc
LD := $(PREFIX)-ld
OBJCOPY := $(PREFIX)-objcopy
OBJDUMP := $(PREFIX)-objdump

CCFLAGS :=  -g -Wall -nostdlib -fno-builtin -mcpu=cortex-a7

NAME := main
BUILD_DIR := build

OBJS = $(BUILD_DIR)/startup.o $(BUILD_DIR)/main.o

.PHONY: all clean

all: $(BUILD_DIR)/$(NAME).bin

$(BUILD_DIR)/$(NAME).bin: $(BUILD_DIR)/$(NAME).elf
	$(OBJCOPY) -O binary -S -g $< $@
	$(OBJDUMP) -D $< > $(BUILD_DIR)/$(NAME).dis

$(BUILD_DIR)/$(NAME).elf:$(OBJS)
	$(LD) -Timux6ul.lds $^ -o $@

$(BUILD_DIR)/%.o: %.s | $(BUILD_DIR)
	$(CC) -g -c $< -o $@

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) $(CCFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)
