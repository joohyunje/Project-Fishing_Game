#ifndef FISHING_DRIVER_H
#define FISHING_DRIVER_H

#include <linux/interrupt.h>
#include <linux/atomic.h>
#include <linux/timer.h>
#include <linux/spinlock.h>
#include <linux/wait.h>
#include <linux/pwm.h>

#define LED_GREEN_GPIO     17
#define LED_YELLOW_GPIO    22
#define LED_RED_GPIO       23
#define LED_BITE_GPIO      24 
#define GPIO_KEY 16
#define TRIG_GPIO 27
#define GPIO_ECHO 20

#define IO_GPIOn_CTRL(n) (0x004 + (n) * 8)

#define RIO_IN 0x0008
#define RIO_SET_OUT 0x2000
#define RIO_SET_OE  0x2004
#define RIO_CLR_OUT 0x3000
#define RIO_CLR_OE  0x3004

#define PADS_GPIOn(n) (0x04 + (n) * 4)

extern unsigned long io_base;
extern unsigned long rio_base;
extern unsigned long pads_base;

/* LED */
extern struct timer_list bite_timer;
extern struct timer_list red_timer;
extern int red_blinking;
extern int red_led_state;

void led_init(int LED);
void led_green_on(void);
void led_green_off(void);
void led_yellow_on(void);
void led_yellow_off(void);
void led_red_on(void);
void led_red_off(void);
void red_timer_handler(struct timer_list *timer);
void led_red_blink(int enable);
void led_bite_on(void);
void led_bite_off(void);
void bite_timer_handler(struct timer_list *timer);
void led_bite_pulse(void);

/* KEY */
extern atomic_t key_flag;
void key_interrupt_init(void);
irqreturn_t key_isr(int irq, void *dev_id);

/* HC-SR04 */
extern wait_queue_head_t my_waitqueue;
extern int my_flag;
extern int isr_count;
extern int dist_us;
extern int measuring;
extern spinlock_t echo_lock;

void hcsr04_init(void);
void hcsr04_trig_high(void);
void hcsr04_trig_low(void);
void hcsr04_interrupt_init(void);
irqreturn_t hcsr04_isr(int irq, void *dev_id);

/* BUZZER */
extern struct pwm_device *buzzer_pwm;
int buzzer_on(int freq);
int buzzer_off(void);

void buzzer_work_init(void);
void buzzer_work_cancel(void);

int buzzer_bite(void);
int buzzer_repeat(int freq, int on_ms, int off_ms);
int buzzer_melody(int success);

#endif
