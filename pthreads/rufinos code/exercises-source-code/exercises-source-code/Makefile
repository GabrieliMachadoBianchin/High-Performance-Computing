CC=gcc
CFLAGS=-Wall
#OPT=-O2
OPT=-O0
#DEBUG=
DEBUG=-g
LFLAGS=-pthread -lm

EXECUTABLES = $(patsubst %.c,%.exe,$(wildcard *.c))

all: $(EXECUTABLES)

%.exe: %.c
	$(CC) $(CFLAGS) $(OPT) $(DEBUG) $< -o $@ $(LFLAGS)

clean:
	rm -rf *.exe *.o test*.er a.out
