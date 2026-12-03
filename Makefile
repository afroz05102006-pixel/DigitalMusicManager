CC     = gcc
CFLAGS = -Wall -Wextra -std=c99 -D_DEFAULT_SOURCE

dmm: main.c dmm.c dmm.h
	$(CC) $(CFLAGS) -o dmm main.c dmm.c

clean:
	rm -f dmm dmm.exe
