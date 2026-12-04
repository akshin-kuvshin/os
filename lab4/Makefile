# author: Danila "akshin_" Axyonov

.PHONY: all clean

obj-m += tsulab.o
tsulab-y := main.o workqueue.o proc.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(CURDIR)

COMPILE_COMMANDS_FILE := compile_commands.json

all:
	make -C $(KDIR) M=$(PWD) modules

clean:
	make -C $(KDIR) M=$(PWD) clean
	rm -f $(COMPILE_COMMANDS_FILE)
