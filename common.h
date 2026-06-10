#ifndef COMMON_H
#define COMMON_H

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define MAX_CARS 20

/* kierunek przejazdu - albo z A do B, albo z B do A, albo nikt nie jedzie */
#define DIR_NONE   0
#define DIR_A_TO_B 1
#define DIR_B_TO_A 2

/* lista numerow samochodow - uzywana i jako "miasto" (zbior) i jako "kolejka" (FIFO) */
typedef struct {
    int data[MAX_CARS];
    int size;
} id_list_t;

void list_push(id_list_t *l, int id);     /* dodaj na koniec */
void list_remove(id_list_t *l, int id);   /* usun po wartosci */

/* stan calego programu - liczniki i listy obu stron mostu */
typedef struct {
    int bridge_car;   /* numer samochodu na moscie albo -1 jak pusty */
    int bridge_dir;   /* DIR_A_TO_B / DIR_B_TO_A / DIR_NONE */
    id_list_t city_A;
    id_list_t city_B;
    id_list_t queue_A;
    id_list_t queue_B;
} state_t;

void state_init(state_t *s, int n);
void state_print(state_t *s);   /* trzeba trzymac mutex stanu! */

void random_sleep(int min_ms, int max_ms);

/* prosty helper - wypisuje blad i konczy program */
void die(const char *msg);

extern int debug_mode;
extern int total_cars;

#endif
