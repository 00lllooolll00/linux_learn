KDIR          ?= $(abspath ../../../../1_SystemPorting/NXP_Linux/build)
ARCH          ?= arm
CROSS_COMPILE ?= arm-linux-gnueabihf-
PWD           := $(shell pwd)
KO_DIRS       := $(abspath ../../modules)
GEN_CDB       := $(abspath ../../../../1_SystemPorting/NXP_Linux/scripts/clang-tools/gen_compile_commands.py)

obj-m += led_dts.o

all:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules
	$(GEN_CDB) -d $(KDIR) -o $(PWD)/compile_commands.json $(PWD)

install: all
	cp -f *.ko $(KO_DIRS)/

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean
