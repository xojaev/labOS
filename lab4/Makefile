obj-m += lab_workqueue.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

load:
	sudo insmod lab_workqueue.ko

unload:
	sudo rmmod lab_workqueue

log:
	sudo dmesg | tail -n 40