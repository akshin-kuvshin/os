# author: Danila "akshin_" Axyonov

.PHONY: all clean

obj-m += tsulab.o
tsulab-y := main.o workqueue.o proc.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(CURDIR)

all:
	make -C $(KDIR) M=$(PWD) modules

clean:
	make -C $(KDIR) M=$(PWD) clean
