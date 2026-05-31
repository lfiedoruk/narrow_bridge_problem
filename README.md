# Waski most - projekt zaliczeniowy

## Autorzy

| Imię i nazwisko  |
|------------------|
| Lukasz Fiedoruk  |
| Lukasz Reglinski |
| Grzegorz Kurys   |

## Opis problemu

Z miasta A do miasta B prowadzi droga, na ktorej znajduje sie waski most.
Po moscie moze przejezdzac tylko jeden samochod naraz (niezaleznie od kierunku).
N samochodow (watkow) nieustannie przejezdza pomiedzy miastami, pokonujac most.
Kazdy samochod ma swoj numer (1..N).

## Wybrane wersje projektu

Zaimplementowane sa OBIE wersje, jako osobne programy:

| Plik wykonywalny | Wersja                                  | Punkty |
|------------------|-----------------------------------------|--------|
| `bridge_sem`     | bez zmiennych warunkowych (mutex + sem) | **8 p**  |
| `bridge_cond`    | ze zmiennymi warunkowymi + FIFO         | **12 p** |

Dodatkowo zaimplementowany jest tryb `-debug` (**+5 p**) - wypisuje
zawartosc kolejek przed mostem oraz listy samochodow w miastach.

**Razem: 25 p**

## Kompilacja

```
make
```

Powstana dwa binarki: `bridge_sem` i `bridge_cond`. Czyszczenie: `make clean`.

## Uruchomienie

```
./bridge_sem  <N> [-debug]
./bridge_cond <N> [-debug]
```

gdzie `N` to liczba samochodow (1..20, limit ustawiony w `common.h` przez `MAX_CARS`).

Program dziala nieustannie - przerywamy go przez `Ctrl+C`.

Przyklady:
```
./bridge_sem 5
./bridge_cond 10 -debug
```

## Format komunikatu

Po kazdej zmianie stanu programu wypisywana jest jedna linia:

```
A-5 10>>> [>> 4 >>] <<<4 6-B
```

Znaczenie:
- `A-5`         - 5 samochodow w miescie A (nie czeka w kolejce)
- `10>>>`       - 10 samochodow czeka w kolejce przed mostem od strony A
- `[>> 4 >>]`   - po moscie jedzie samochod nr 4 z A do B
                  (`[<< N <<]` oznaczaloby jazde z B do A,
                   `[       ]` - most pusty)
- `<<<4`        - 4 samochody czekaja w kolejce przed mostem od strony B
- `6-B`         - 6 samochodow w miescie B

### Tryb debug

Po uruchomieniu z `-debug` na koncu linii dodatkowo pojawiaja sie konkretne
numery aut w kazdej "lokacji":

```
A-3 1>>> [>> 4 >>] <<<0 1-B   A:[1,2,5] qA:[3] qB:[] B:[6]
```

## Mechanizmy synchronizacji

### `bridge_sem` (wersja z semaforem)

- **mutex `state_mutex`** chroni caly wspolny stan (liczniki, listy ID
  samochodow, dane o tym kto jest na moscie). Pod tym samym mutexem
  wywolywana jest funkcja wypisujaca komunikat, dzieki czemu kazdy
  wypis pokazuje SPOJNY stan (zero race condition).
- **semafor binarny `bridge_sem`** (wartosc poczatkowa = 1) reprezentuje
  miejsce na moscie. `sem_wait` blokuje gdy most zajety, `sem_post`
  zwalnia most i budzi pierwszego z kolejki w semaforze.

Wazne: `sem_wait` jest wolane BEZ trzymania state_mutex, inaczej
nastapilby deadlock (nikt nie moglby zwolnic mostu, bo nikt nie
moglby wejsc do sekcji krytycznej).

### `bridge_cond` (wersja ze zmiennymi warunkowymi)

- **mutex** - jak wyzej, chroni caly stan i komunikat.
- **zmienna warunkowa `cond`** - na niej spia watki czekajace na most.
  Po zwolnieniu mostu wykonywany jest `pthread_cond_broadcast`, ktory
  budzi wszystkich; tylko ten z odpowiednim numerem biletu kontynuuje,
  reszta wraca na `pthread_cond_wait`. Petla `while` zabezpiecza przed
  spurious wakeup-ami.
- **licznik biletow `next_ticket`/`serving_ticket`** - realizacja
  kolejki FIFO wymaganej w tresci zadania. Watek przy wejsciu do
  kolejki pobiera atomowo (pod mutexem) kolejny bilet. Wjechac na
  most moze tylko ten, ktorego bilet rowna sie `serving_ticket`.
  Dzieki temu samochody przejezdzaja w kolejnosci zgloszen, niezaleznie
  z ktorej strony (A czy B) przyszly i w jakiej kolejnosci system
  pobudzi watki z `cond_wait`.
- **flaga `bridge_busy`** - druga czesc warunku (most musi byc wolny).

Mutex jest zwalniany na czas "fizycznego" przejazdu mostem (`random_sleep`),
zeby inne watki mogly w tym czasie wchodzic do kolejki.

## Struktura plikow

```
common.h        - wspolne typy i deklaracje (lista ID, struktura stanu, MAX_CARS)
common.c        - implementacja list, wypisywania stanu, losowy sleep
bridge_sem.c    - wersja z semaforem (8 p)
bridge_cond.c   - wersja ze zmiennymi warunkowymi (12 p)
Makefile        - reguly kompilacji
 README.md       - ten plik
```

## Uwagi do implementacji

- Samochody pracuja "w miastach" przez losowy czas 200-2500 ms
  (uzywam `nanosleep`, NIE `sleep(1)` z stalym czasem).
- Przejazd przez most takze trwa losowy czas 100-500 ms.
- Caly stan modyfikowany i wypisywany jest pod tym samym mutexem -
  nie ma mozliwosci wyscigu (race condition).
- Nigdy nie ma dwoch samochodow na moscie - gwarantuje to:
  - w wersji semaforowej: semafor binarny o wartosci 1,
  - w wersji z cond: flaga `bridge_busy` sprawdzana w petli pod mutexem.
- Watki dzialaja nieustannie (`while(1)`), program konczymy `Ctrl+C`.
- Pula watkow jest tworzona przez `pthread_create` (Linux API),
  zadne `system()`/`popen()` nie sa uzywane.
