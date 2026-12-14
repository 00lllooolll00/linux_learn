KDIR          ?= $(abspath ../../NXP_Linux/build)
ARCH          ?= arm
CROSS_COMPILE ?= arm-linux-gnueabihf-
PWD           := $(shell pwd)
NFS_LAB       := $(abspath ../../../NFS/lab)
GEN_CDB       := $(abspath ../../NXP_Linux/scripts/clang-tools/gen_compile_commands.py)

obj-m += chrdev.o

all:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules
	$(GEN_CDB) -d $(KDIR) -o $(PWD)/compile_commands.json $(PWD)

install: all
	cp -f *.ko $(NFS_LAB)/

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean
