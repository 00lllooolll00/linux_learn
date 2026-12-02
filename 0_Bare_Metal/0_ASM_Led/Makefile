PREFIX ?= arm-linux-gnueabihf

NAME = led
SRC = led.s
ADDR = 0x87800000

led.bin:$(SRC)
	$(PREFIX)-gcc -g -c $(SRC) -o $(NAME).o
	$(PREFIX)-ld -Ttext $(ADDR) $(NAME).o -o $(NAME).elf
	$(PREFIX)-objcopy -O binary -S -g $(NAME).elf $(NAME).bin
	$(PREFIX)-objdump -D $(NAME).elf > $(NAME).dis

clean:
	rm -rf *.o $(NAME).bin $(NAME).elf $(NAME).dis
