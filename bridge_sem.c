/*
 * Waski most - wersja BEZ zmiennych warunkowych [8 p]
 *
 * Uzywam dwoch mechanizmow:
 *  - mutex (state_mutex) chroni caly stan programu (liczniki, listy, dane
 *    o samochodzie na moscie). Pod tym samym mutexem wypisuje sie komunikat,
 *    zeby nigdy nie pokazac niespojnego stanu.
 *  - semafor binarny (bridge_sem, wartosc poczatkowa 1) reprezentuje "miejsce
 *    na moscie". Pojedyncze sem_wait pobiera most, sem_post go zwalnia.
 *    Wartosc=1 gwarantuje ze tylko jeden samochod naraz jest na moscie.
 *
 * Wazne: sem_wait jest wolany BEZ trzymania state_mutex - inaczej caly
 * program by sie zakleszczyl, bo nikt nie moglby zwolnic mostu.
 */

#include "common.h"
#include <semaphore.h>

pthread_mutex_t state_mutex = PTHREAD_MUTEX_INITIALIZER;
sem_t bridge_sem;
state_t state;

void cross(int id, int dir) {
    id_list_t *src_city, *src_q, *dst_city;

    if (dir == DIR_A_TO_B) {
        src_city = &state.city_A;
        src_q    = &state.queue_A;
        dst_city = &state.city_B;
    } else {
        src_city = &state.city_B;
        src_q    = &state.queue_B;
        dst_city = &state.city_A;
    }

    /* wchodze do kolejki przed mostem */
    if (pthread_mutex_lock(&state_mutex) != 0) die("pthread_mutex_lock");
    list_remove(src_city, id);
    list_push(src_q, id);
    state_print(&state);
    if (pthread_mutex_unlock(&state_mutex) != 0) die("pthread_mutex_unlock");

    /* czekam na wolny most - blokuje az ktos zrobi sem_post */
    if (sem_wait(&bridge_sem) != 0) die("sem_wait");

    /* wjezdzam na most */
    if (pthread_mutex_lock(&state_mutex) != 0) die("pthread_mutex_lock");
    list_remove(src_q, id);
    state.bridge_car = id;
    state.bridge_dir = dir;
    state_print(&state);
    if (pthread_mutex_unlock(&state_mutex) != 0) die("pthread_mutex_unlock");

    /* przejazd zajmuje chwile */
    random_sleep(100, 500);

    /* zjezdzam z mostu - najpierw aktualizacja stanu, potem dopiero
     * sem_post, zeby kolejny watek nie zobaczyl "dwoch samochodow" */
    if (pthread_mutex_lock(&state_mutex) != 0) die("pthread_mutex_lock");
    state.bridge_car = -1;
    state.bridge_dir = DIR_NONE;
    list_push(dst_city, id);
    state_print(&state);
    if (pthread_mutex_unlock(&state_mutex) != 0) die("pthread_mutex_unlock");

    if (sem_post(&bridge_sem) != 0) die("sem_post");
}

void *car_thread(void *arg) {
    int id = *(int*)arg;
    int dir = DIR_A_TO_B;

    while (1) {
        random_sleep(200, 2500);   /* "praca" w miescie */
        cross(id, dir);
        dir = (dir == DIR_A_TO_B) ? DIR_B_TO_A : DIR_A_TO_B;
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    int n = 0;
    int i;
    pthread_t threads[MAX_CARS];
    int ids[MAX_CARS];

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-debug") == 0)
            debug_mode = 1;
        else
            n = atoi(argv[i]);
    }

    if (n <= 0 || n > MAX_CARS) {
        fprintf(stderr, "Blad: nieprawidlowa liczba samochodow.\n");
        fprintf(stderr, "Uzycie: %s <N> [-debug]    (1 <= N <= %d)\n", argv[0], MAX_CARS);
        return 1;
    }

    total_cars = n;
    srand(time(NULL));
    state_init(&state, n);
    if (sem_init(&bridge_sem, 0, 1) != 0) die("sem_init");

    state_print(&state);

    for (i = 0; i < n; i++) {
        ids[i] = i + 1;
        if (pthread_create(&threads[i], NULL, car_thread, &ids[i]) != 0) {
            fprintf(stderr, "Blad: nie udalo sie utworzyc watku dla samochodu %d\n", i + 1);
            return 1;
        }
    }

    for (i = 0; i < n; i++)
        if (pthread_join(threads[i], NULL) != 0) die("pthread_join");

    return 0;
}
