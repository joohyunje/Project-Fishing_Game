obj-m := fishing_driver.o
fishing_driver-y := fishing_main.o led.o key.o hcsr04.o buzzer.o

KERNELDIR := /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)
CC := aarch64-linux-gnu-gcc

default:
	$(MAKE) -C $(KERNELDIR) M=$(PWD) modules
	$(CC) -Wall -pthread -o apptest apptest.c game_display.c
	dtc -@ -I dts -O dtb -o my-fishing.dtbo my-fishing-overlay.dts

clean:
	rm -f *.o *.ko *.mod *.mod.c modules.order Module.symvers
	rm -f .*.*.cmd .*.*.*.cmd
	rm -rf .tmp_versions
	rm -f apptest
	rm -f *.dtbo
