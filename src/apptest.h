#ifndef APPTEST_H
#define APPTEST_H

#include <pthread.h>
#include <signal.h>

#define DEV_NAME "/dev/myfishing"
#define RBUF_MAX 100

#define BITE_TIMEOUT    1000
#define GAME_INTERVAL   20000
#define BREAK_TIMEOUT    700
#define LOOSE_TIMEOUT   2000

#define HP_INTERVAL     200
#define HP_DAMAGE       2
#define HP_RECOVERY     1

#define SUCCESS_TIMEOUT 1500
#define DISPLAY_INTERVAL 100000
#define MAX_TENSION 185
#define FISH_COUNT 4

enum game_state {
    GAME_READY,
    GAME_WAITING,
    GAME_NIBBLE,
    GAME_BITE,
    GAME_FIGHT,
    GAME_SUCCESS,
    GAME_FAIL
};

enum tension_state {
    TENSION_NONE,
    TENSION_LOOSE,
    TENSION_GOOD,
    TENSION_DANGER,
    TENSION_BREAK
};

struct display_info {
    enum game_state state;
    enum tension_state tension_status;

    int fish_type;
    int fish_hp;
    int fish_max_hp;
    int total_score;

    double distance;
    int distance_valid;

    int player_force;
    int fish_force;
    int tension;

    int nibble_count;
    const char *fail_reason;
};

struct fish_info {
    const char *name;
    int hp;
    int score;
    int force[3];
};

extern pthread_mutex_t g_mutex;

extern double g_distance;
extern int g_key;
extern int g_running;
extern int g_distance_valid;

extern int g_fish_type;
extern int g_fish_force;
extern long long g_fish_deadline;

extern struct display_info g_display;
extern const struct fish_info fish_table[];
extern volatile sig_atomic_t g_stop;

void *display_thread(void *arg);

#endif
