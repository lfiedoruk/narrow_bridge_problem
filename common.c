#include "common.h"

int debug_mode = 0;
int total_cars = 0;

void list_push(id_list_t *l, int id) {
    l->data[l->size] = id;
    l->size++;
}

void list_remove(id_list_t *l, int id) {
    int i, j;
    for (i = 0; i < l->size; i++) {
        if (l->data[i] == id) {
            for (j = i + 1; j < l->size; j++)
                l->data[j - 1] = l->data[j];
            l->size--;
            return;
        }
    }
}

void state_init(state_t *s, int n) {
    int i;
    s->bridge_car = -1;
    s->bridge_dir = DIR_NONE;
    s->city_A.size = 0;
    s->city_B.size = 0;
    s->queue_A.size = 0;
    s->queue_B.size = 0;
    /* na poczatku wszystkie samochody sa w miescie A */
    for (i = 1; i <= n; i++)
        list_push(&s->city_A, i);
}

void state_print(state_t *s) {
    int i;

    /* most: [>> N >>] albo [<< N <<] albo pusty */
    printf("A-%d %d>>> ", s->city_A.size, s->queue_A.size);
    if (s->bridge_dir == DIR_A_TO_B)
        printf("[>> %d >>]", s->bridge_car);
    else if (s->bridge_dir == DIR_B_TO_A)
        printf("[<< %d <<]", s->bridge_car);
    else
        printf("[       ]");
    printf(" <<<%d %d-B", s->queue_B.size, s->city_B.size);

    if (debug_mode) {
        printf("   A:[");
        for (i = 0; i < s->city_A.size; i++)
            printf("%s%d", i ? "," : "", s->city_A.data[i]);
        printf("] qA:[");
        for (i = 0; i < s->queue_A.size; i++)
            printf("%s%d", i ? "," : "", s->queue_A.data[i]);
        printf("] qB:[");
        for (i = 0; i < s->queue_B.size; i++)
            printf("%s%d", i ? "," : "", s->queue_B.data[i]);
        printf("] B:[");
        for (i = 0; i < s->city_B.size; i++)
            printf("%s%d", i ? "," : "", s->city_B.data[i]);
        printf("]");
    }

    printf("\n");
    fflush(stdout);
}

void random_sleep(int min_ms, int max_ms) {
    int ms = min_ms + rand() % (max_ms - min_ms + 1);
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

void die(const char *msg) {
    fprintf(stderr, "Blad: %s\n", msg);
    exit(1);
}
