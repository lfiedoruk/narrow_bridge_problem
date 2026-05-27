CC = gcc
CFLAGS = -Wall -pthread
LDFLAGS = -pthread

all: bridge_sem bridge_cond

bridge_sem: bridge_sem.c common.c common.h
	$(CC) $(CFLAGS) -o bridge_sem bridge_sem.c common.c $(LDFLAGS)

bridge_cond: bridge_cond.c common.c common.h
	$(CC) $(CFLAGS) -o bridge_cond bridge_cond.c common.c $(LDFLAGS)

clean:
	rm -f bridge_sem bridge_cond

.PHONY: all clean
