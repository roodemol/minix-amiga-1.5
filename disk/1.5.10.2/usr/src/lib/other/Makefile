# Makefile for non-ansi/posix C library functions.

CFLAGS	= -O


$f.o:	$f.c
	$(CC) $(CFLAGS) -c $f.c

all:
	$(CC) $(CFLAGS) -c *.c

clean:
	rm -f *.o *~ core
