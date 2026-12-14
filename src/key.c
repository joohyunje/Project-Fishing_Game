#include <linux/io.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/atomic.h>

#include "fishing_driver.h"

atomic_t key_flag = ATOMIC_INIT(0);

void key_interrupt_init(void)
{
	iowrite32((ioread32((void  *)(pads_base + PADS_GPIOn(GPIO_KEY))) & ~(0x3 << 2)) | (0x1 << 6), (void  *)(pads_base + PADS_GPIOn(GPIO_KEY)));
}

/*key 채터링 방지-request_threaded_irq*/
irqreturn_t key_isr(int irq, void *dev_id)
{
	static int count;
	unsigned int data;

	msleep(20);

	data = ioread32((void *)(rio_base + RIO_IN)) & (0x1 << GPIO_KEY);

	if((data & (0x1<<GPIO_KEY))==0){
		atomic_set(&key_flag,1);
		printk("fishing: key_isr(): count = %d\n", ++count);
	}

	return IRQ_HANDLED;
}
