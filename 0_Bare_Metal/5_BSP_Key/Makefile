PREFIX ?= arm-linux-gnueabihf
CC := $(PREFIX)-gcc
LD := $(PREFIX)-ld
OBJCOPY := $(PREFIX)-objcopy
OBJDUMP := $(PREFIX)-objdump

CCFLAGS := -g -Wall -nostdlib -mcpu=cortex-a7 -mgeneral-regs-only

NAME := main
BUILD_DIR := build

INCDIRS := include/bsp\
			include/imx6ul_drivers\
			include

SRCDIRS := src\
			src/bsp\

SFILES := $(foreach dir, $(SRCDIRS), $(wildcard $(dir)/*.s))
CFILES := $(foreach dir, $(SRCDIRS), $(wildcard $(dir)/*.c))

SFILESNDIR := $(notdir $(SFILES))
CFILESNDIR := $(notdir $(CFILES))

SOBJS := $(patsubst %, $(BUILD_DIR)/%, $(SFILESNDIR:.s=.o))
COBJS := $(patsubst %, $(BUILD_DIR)/%, $(CFILESNDIR:.c=.o))
INCLUDES := $(patsubst %, -I%, $(INCDIRS))
OBJS := $(SOBJS) $(COBJS)

VPATH := $(SRCDIRS)

.PHONY: all clean

all:$(BUILD_DIR)/$(NAME).bin

$(BUILD_DIR)/$(NAME).bin: $(BUILD_DIR)/$(NAME).elf
	$(OBJCOPY) -O binary -S -g $^ $@
	$(OBJDUMP) -D $< > $(BUILD_DIR)/$(NAME).dis

$(BUILD_DIR)/$(NAME).elf: $(OBJS)
	$(LD) -Timux6ul.lds $^ -o $@

$(SOBJS): $(BUILD_DIR)/%.o: %.s | $(BUILD_DIR)
	$(CC) -g -c $(INCLUDES) $< -o $@

$(COBJS): $(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) -c $(CCFLAGS) $(INCLUDES) $< -o $@

$(BUILD_DIR):
	mkdir -p build

clean:
	rm -rf build
