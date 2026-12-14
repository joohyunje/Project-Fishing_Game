#include <linux/io.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/spinlock.h>

#include "fishing_driver.h"

struct timer_list bite_timer;
struct timer_list red_timer;
static DEFINE_SPINLOCK(red_timer_lock);

int red_blinking = 0;
int red_led_state = 0;

void led_init(int LED)
{
	iowrite32((0x1 << LED), (void  *)(rio_base + RIO_CLR_OUT));
	iowrite32((0x1 << LED), (void  *)(rio_base + RIO_SET_OE));
	iowrite32((ioread32((void  *)(io_base + IO_GPIOn_CTRL(LED))) & ~((0xf << 12) | (0x1f << 0))) | (0x5 << 0), (void  *)(io_base + IO_GPIOn_CTRL(LED)));
	iowrite32((ioread32((void  *)(pads_base + PADS_GPIOn(LED))) & ~(0x1 << 7)) | (0x1 << 6), (void  *)(pads_base + PADS_GPIOn(LED)));
}

void led_green_on(void)
{
    iowrite32((0x1 << LED_GREEN_GPIO), (void  *)(rio_base + RIO_SET_OUT));
}

void led_green_off(void)
{
    iowrite32((0x1 << LED_GREEN_GPIO), (void  *)(rio_base + RIO_CLR_OUT));
}

void led_yellow_on(void)
{
    iowrite32((0x1 << LED_YELLOW_GPIO), (void  *)(rio_base + RIO_SET_OUT));
}

void led_yellow_off(void)
{
    iowrite32((0x1 << LED_YELLOW_GPIO), (void  *)(rio_base + RIO_CLR_OUT));
}

void led_red_on(void)
{
    iowrite32((0x1 << LED_RED_GPIO), (void  *)(rio_base + RIO_SET_OUT));
}

void led_red_off(void)
{
    iowrite32((0x1 << LED_RED_GPIO), (void  *)(rio_base + RIO_CLR_OUT));
}

void red_timer_handler(struct timer_list *timer)
{
	unsigned long flags;

	spin_lock_irqsave(&red_timer_lock,flags);
	
	if(red_blinking){
		if(red_led_state){
			led_red_off();
			red_led_state =0;
		}else{
			led_red_on();
			red_led_state =1;
		}

		mod_timer(&red_timer,jiffies + HZ*250/1000);
	}

	spin_unlock_irqrestore(&red_timer_lock,flags);

}

void led_red_blink(int enable)
{
	unsigned long flags;

	spin_lock_irqsave(&red_timer_lock,flags);

	if(enable) {
        if(!red_blinking) {
            red_blinking = 1;
            red_led_state = 1;

            led_red_on();

            mod_timer(&red_timer,
                      jiffies + msecs_to_jiffies(250));
        }
    } else {
        red_blinking = 0;
    }

    spin_unlock_irqrestore(&red_timer_lock, flags);

    if(!enable) {
        timer_delete_sync(&red_timer);
    }
}

void led_bite_on(void)
{
    iowrite32((0x1 << LED_BITE_GPIO), (void  *)(rio_base + RIO_SET_OUT));
}

void led_bite_off(void)
{
    iowrite32((0x1 << LED_BITE_GPIO), (void  *)(rio_base + RIO_CLR_OUT));
}

void bite_timer_handler(struct timer_list *timer)
{
	led_bite_off();
}

void led_bite_pulse(void)
{
	timer_delete_sync(&bite_timer);

	led_bite_on();

	mod_timer(&bite_timer, jiffies + HZ * 150 / 1000);
}
