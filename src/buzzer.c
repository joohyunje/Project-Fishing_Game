#include <linux/pwm.h>
#include <linux/errno.h>
#include <linux/time64.h>
#include <linux/workqueue.h>
#include <linux/jiffies.h>
#include <linux/printk.h>
#include <linux/kernel.h>

#include "fishing_driver.h"

struct pwm_device *buzzer_pwm;

static struct delayed_work buzzer_work;

static int buzzer_repeating = 0;
static int buzzer_state = 0;
static int buzzer_freq;
static int buzzer_on_ms;
static int buzzer_off_ms;


struct buzzer_note {
	int freq;
    int duration;
};

static const struct buzzer_note success_notes[] = {
	{523, 150},
    {659, 150},
    {784, 150},
    {1047, 300}
};

static const struct buzzer_note fail_notes[] = {
    {587, 500},   
    {554, 500},   
    {523, 500},   
    {494, 500},   
    {466, 1500} 
};
static const struct buzzer_note *buzzer_notes;

static int buzzer_note_count;
static int buzzer_note_index;

int buzzer_on(int freq)
{
	struct pwm_state state;

	if(freq <= 0) {
		return -EINVAL;
	}

	pwm_init_state(buzzer_pwm, &state);
	state.period = NSEC_PER_SEC / freq;
	state.duty_cycle = state.period / 2;
	state.enabled = true;

	return pwm_apply_might_sleep(buzzer_pwm, &state);
}

int buzzer_off(void)
{
	struct pwm_state state;

	pwm_init_state(buzzer_pwm, &state);
	state.duty_cycle = 0;
	state.enabled = false;
	return pwm_apply_might_sleep(buzzer_pwm, &state);
}

static int buzzer_play_note(void)
{
	int ret;

	ret = buzzer_on(buzzer_notes[buzzer_note_index].freq);

	if(ret){
		return ret;
	}

	schedule_delayed_work(&buzzer_work,HZ*(buzzer_notes[buzzer_note_index].duration)/1000);	

	return 0;
}

int buzzer_bite(void)
{
	int ret;
	
	buzzer_work_cancel();

	ret = buzzer_on(1000);

	if(ret){
		return ret;
	}

	schedule_delayed_work(&buzzer_work,HZ*150/1000);	
	
	return 0;
}

int buzzer_repeat (int freq, int on_ms, int off_ms)
{
	int ret;
	
	buzzer_work_cancel();

	buzzer_freq = freq;
    buzzer_on_ms = on_ms;
    buzzer_off_ms = off_ms;

	ret = buzzer_on(buzzer_freq);

	if(ret){
		return ret;
	}

	buzzer_repeating = 1;
    buzzer_state = 1;

    schedule_delayed_work(&buzzer_work,HZ*(buzzer_on_ms)/1000);

	return 0;
}

int buzzer_melody(int success)
{
    int ret;

    buzzer_work_cancel();

    if(success) {
        buzzer_notes = success_notes;
        buzzer_note_count = ARRAY_SIZE(success_notes);
    } else {
        buzzer_notes = fail_notes;
        buzzer_note_count = ARRAY_SIZE(fail_notes);
    }

    buzzer_note_index = 0;

    ret = buzzer_play_note();

    if(ret) {
        buzzer_notes = NULL;
        buzzer_off();
        return ret;
    }

    return 0;
}

static void buzzer_work_handler(struct work_struct *work)
{
    int ret;

	if(buzzer_notes != NULL){
		buzzer_note_index++;
		if(buzzer_note_index >= buzzer_note_count) {
            buzzer_notes = NULL;
            buzzer_state = 0;
            ret = buzzer_off();

            if(ret) {
                goto err;
            }
		
            return;
        }
		ret = buzzer_play_note();

        if(ret) {
            goto err;
        }
        return;	
	}

    if(buzzer_repeating) {
        if(buzzer_state) {
            ret = buzzer_off();
            if(ret) {
                goto err;
            }
            buzzer_state = 0;
            schedule_delayed_work(&buzzer_work,HZ*(buzzer_off_ms)/1000);
        } else {
            ret = buzzer_on(buzzer_freq);
            if(ret) {
                goto err;
            }
            buzzer_state = 1;
            schedule_delayed_work(&buzzer_work,HZ*(buzzer_on_ms)/1000);
        }
    } else {
        if(buzzer_off()) {
            printk("fishing: buzzer off failed\n");
        }

        buzzer_state = 0;
    }

    return;

err:
    printk("fishing: buzzer control failed\n");
    buzzer_off();
    buzzer_state = 0;
    buzzer_repeating = 0;
	buzzer_notes = NULL;
}

void buzzer_work_init(void)
{
    INIT_DELAYED_WORK(&buzzer_work, buzzer_work_handler);
}

void buzzer_work_cancel(void)
{
    cancel_delayed_work_sync(&buzzer_work);

	buzzer_repeating = 0;
    buzzer_state = 0;

	buzzer_notes = NULL;
    buzzer_note_count = 0;
    buzzer_note_index = 0;
}

