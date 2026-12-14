#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include "apptest.h"

static const char *get_game_state_name(enum game_state state)
{
    switch(state) {

        case GAME_READY:
            return "READY";

        case GAME_WAITING:
            return "WAITING";

        case GAME_NIBBLE:
            return "NIBBLE";

        case GAME_BITE:
            return "BITE";

        case GAME_FIGHT:
            return "FIGHT";

        case GAME_SUCCESS:
            return "SUCCESS";

        case GAME_FAIL:
            return "FAIL";

        default:
            return "UNKNOWN";
    }
}

/* 현재 값에 비례하여 게이지 출력 */
static void print_bar(int value, int max)
{
    int i;
    int filled = 0;

    /* 채워야 하는 칸의 개수 계산 */
    if(max > 0) {
        filled = value * 30 / max;
    }

    /* 게이지 범위 제한 */
    if(filled < 0) {
        filled = 0;
    } else if(filled > 30) {
        filled = 30;
    }

    printf(" [");

    /* 총 30칸 출력 */
    for(i = 0; i < 30; i++) {
        if(i < filled) {
            printf("#");
        } else {
            printf("-");
        }
    }

    printf("]\n");
}

static void display_draw(const struct display_info *info)
{
    /* 커서를 화면 맨 위로 이동 */
    printf("\033[H");

    /* 기존 화면 지우기 */
    printf("\033[J");

    printf("================================================\n");
    printf("                 FISHING GAME                   \n");
    printf("================================================\n");

    printf(" SCORE : %-10d STATE : %s\n",
           info->total_score,
           get_game_state_name(info->state));

    printf("------------------------------------------------\n");
    printf("\n");

    switch(info->state) {

        case GAME_READY:

            printf("        Ready to go fishing?\n");
            printf("\n");
            printf("        Press KEY to start!\n");

            break;

        case GAME_WAITING:

            printf("        Fishing started!\n");
            printf("\n");
            printf("        Waiting for fish...\n");

            break;

        case GAME_NIBBLE:

            printf("        Fish is approaching...\n");
            printf("\n");
            printf("        Wait for the BITE signal!\n");

            break;

        case GAME_BITE:

            printf("        !!!!!!! BITE !!!!!!!\n");
            printf("\n");
            printf("        PRESS KEY NOW!\n");

            break;

        case GAME_FIGHT:

            if(info->fish_type >= 0 &&
               info->fish_type < FISH_COUNT) {

                printf(" FISH : %s\n",
                       fish_table[info->fish_type].name);
            }

            printf(" HP   : %d / %d\n",
                   info->fish_hp,
                   info->fish_max_hp);

                   /* HP 게이지 출력 */
            print_bar(info->fish_hp, info->fish_max_hp);

            printf("------------------------------------------------\n");

            if(!info->distance_valid) {

                printf(" Distance unavailable!\n");

                break;
            }

            printf(" Distance     : %.2f cm\n", info->distance);
            printf(" Player Force : %d\n", info->player_force);
            printf(" Fish Force   : %d\n", info->fish_force);
            printf(" Tension      : %d\n", info->tension);

            /* 장력 게이지 출력 */
            print_bar(info->tension, MAX_TENSION);

            printf(" Target       : 65 ~ 100\n");

            printf("------------------------------------------------\n");

            switch(info->tension_status) {

                case TENSION_LOOSE:
                    printf(" LOOSE! Pull the fishing line!\n");
                    break;

                case TENSION_GOOD:
                    printf(" GOOD! Keep your position!\n");
                    break;

                case TENSION_DANGER:
                    printf(" DANGER! Loosen the fishing line!\n");
                    break;

                case TENSION_BREAK:
                    printf(" WARNING! Line is about to snap!\n");
                    break;

                default:
                    break;
            }

            break;

        case GAME_SUCCESS:

            printf("        ===== SUCCESS =====\n");
            printf("\n");

            if(info->fish_type >= 0 &&
               info->fish_type < FISH_COUNT) {

                printf(" Caught Fish  : %s\n",
                       fish_table[info->fish_type].name);

                printf(" Earned Score : +%d\n",
                       fish_table[info->fish_type].score);
            }

            break;

        case GAME_FAIL:

            printf("        ===== FAILED =====\n");
            printf("\n");

            printf(" %s\n", info->fail_reason);

            break;

        default:
            break;
    }

    printf("\n");
    printf("------------------------------------------------\n");
    printf(" Ctrl+C : Exit Game\n");
    printf("================================================\n");

    /* 즉시 화면에 출력 */
    fflush(stdout);
}

void *display_thread(void *arg)
{
    int running;

    struct display_info info; 

    pid_t tid = syscall(__NR_gettid);

    printf("[%d] Display Thread started\n", tid);

    while(1) {

        /* 스레드 실행 상태 확인 */
        pthread_mutex_lock(&g_mutex);
        running = g_running;
        info = g_display;
        pthread_mutex_unlock(&g_mutex);

        /* 종료 요청 확인 */
        if(!running) {
            break;
        }

        display_draw(&info);
        usleep(DISPLAY_INTERVAL);
    }

    printf("[%d] Display Thread finished\n", tid);

    return NULL;
}

