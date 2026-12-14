#include <linux/io.h>
#include <linux/interrupt.h>
#include <linux/ktime.h>
#include <linux/wait.h>
#include <linux/spinlock.h>
#include <linux/sched.h>

#include "fishing_driver.h"

DECLARE_WAIT_QUEUE_HEAD(my_waitqueue);
int my_flag;
int isr_count;
int dist_us;
int measuring;
DEFINE_SPINLOCK(echo_lock);

void hcsr04_init(void)
{
	iowrite32((0x1 << TRIG_GPIO), (void  *)(rio_base + RIO_CLR_OUT));
	iowrite32((0x1 << TRIG_GPIO), (void  *)(rio_base + RIO_SET_OE));
	iowrite32((ioread32((void  *)(io_base + IO_GPIOn_CTRL(TRIG_GPIO))) & ~((0xf << 12) | (0x1f << 0))) | (0x5 << 0), (void  *)(io_base + IO_GPIOn_CTRL(TRIG_GPIO)));
	iowrite32((ioread32((void  *)(pads_base + PADS_GPIOn(TRIG_GPIO))) & ~(0x1 << 7)) | (0x1 << 6), (void  *)(pads_base + PADS_GPIOn(TRIG_GPIO)));
}

void hcsr04_trig_high(void)
{
	iowrite32((0x1 << TRIG_GPIO), (void  *)(rio_base + RIO_SET_OUT));
}

void hcsr04_trig_low(void)
{
	iowrite32((0x1 << TRIG_GPIO), (void  *)(rio_base + RIO_CLR_OUT));
}

void hcsr04_interrupt_init(void)
{
	iowrite32((ioread32((void  *)(pads_base + PADS_GPIOn(GPIO_ECHO))) & ~(0x3 << 2)) | (0x1 << 6), (void  *)(pads_base + PADS_GPIOn(GPIO_ECHO)));
}

irqreturn_t hcsr04_isr(int irq, void *dev_id)
{
	static ktime_t start;
	ktime_t end, time;
	unsigned long flags;
	int wait_flag =0;

	spin_lock_irqsave(&echo_lock,flags);

	if(!measuring) {
		spin_unlock_irqrestore(&echo_lock,flags);
		return IRQ_HANDLED;
	}

	isr_count++;

	if(isr_count == 1) {
		start = ktime_get();
	} else if(isr_count == 2) {
		end = ktime_get();
		time = ktime_sub(end, start);
		dist_us = ktime_to_us(time);
		measuring = 0;

		WRITE_ONCE(my_flag, 1);
		wait_flag=1;
	}

	spin_unlock_irqrestore(&echo_lock,flags);
	
	if(wait_flag){
		wake_up_interruptible(&my_waitqueue);
	}

	return IRQ_HANDLED;
}
