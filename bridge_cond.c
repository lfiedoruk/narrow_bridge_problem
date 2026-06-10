/*
 * Waski most - wersja ZE zmiennymi warunkowymi [12 p]
 *
 * Uzywam trzech mechanizmow:
 *  - mutex - chroni caly stan programu (liczniki, listy, flagi). Wypisywanie
 *    komunikatu tez jest pod mutexem, zeby pokazywal spojny stan.
 *  - cond (zmienna warunkowa) - na niej spia watki czekajace na most.
 *    Po zwolnieniu mostu robie cond_broadcast, ktore budzi wszystkich; tylko
 *    ten z odpowiednim numerem biletu przechodzi dalej, reszta wraca na cond_wait.
 *    Sprawdzanie w petli while chroni przed "spurious wakeup".
 *  - licznik biletow (next_ticket / serving_ticket) - implementacja FIFO.
 *    Watek wchodzac do kolejki pobiera kolejny bilet (atomowo pod mutexem).
 *    Na most moze wjechac TYLKO ten, ktorego bilet == serving_ticket.
 *    Dzieki temu samochody przejezdzaja w kolejnosci zgloszen, niezaleznie
 *    z ktorej strony przyszly.
 *
 * Flaga bridge_busy mowi czy most jest aktualnie zajety. Warunek czekania:
 *   bridge_busy == 1  LUB  my_ticket != serving_ticket
 */

#include "common.h"

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t  cond  = PTHREAD_COND_INITIALIZER;

long next_ticket = 0;       /* nastepny bilet do wydania */
long serving_ticket = 0;    /* bilet ktory ma teraz prawo wjechac */
int  bridge_busy = 0;

state_t state;

void cross(int id, int dir) {
    long my_ticket;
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

    if (pthread_mutex_lock(&mutex) != 0) die("pthread_mutex_lock");

    /* atomowo: wchodze do kolejki i pobieram bilet (decyduje o kolejnosci FIFO) */
    my_ticket = next_ticket;
    next_ticket++;
    list_remove(src_city, id);
    list_push(src_q, id);
    state_print(&state);

    /* spij dopoki most zajety albo to nie moja kolej.
     * pthread_cond_wait zwalnia mutex na czas spania i bierze go z powrotem */
    while (bridge_busy || my_ticket != serving_ticket) {
        if (pthread_cond_wait(&cond, &mutex) != 0) die("pthread_cond_wait");
    }

    /* wjezdzam na most */
    bridge_busy = 1;
    serving_ticket++;
    list_remove(src_q, id);
    state.bridge_car = id;
    state.bridge_dir = dir;
    state_print(&state);

    if (pthread_mutex_unlock(&mutex) != 0) die("pthread_mutex_unlock");

    /* sam przejazd bez trzymania mutexu, zeby inne watki mogly wchodzic do kolejki */
    random_sleep(100, 500);

    if (pthread_mutex_lock(&mutex) != 0) die("pthread_mutex_lock");

    /* zjezdzam z mostu */
    bridge_busy = 0;
    state.bridge_car = -1;
    state.bridge_dir = DIR_NONE;
    list_push(dst_city, id);
    state_print(&state);

    /* budze wszystkich - ten z biletem == serving_ticket pojedzie,
     * pozostali w petli while wroca do snu */
    if (pthread_cond_broadcast(&cond) != 0) die("pthread_cond_broadcast");

    if (pthread_mutex_unlock(&mutex) != 0) die("pthread_mutex_unlock");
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
