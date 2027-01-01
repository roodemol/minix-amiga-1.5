# Makefile for M68000 specific parts of the Minix C library.

AS	= cc -c -DACK


$f.o:	$f.s
	$(AS) $f.s

all:
	$(AS) *.s

clean:
	rm -f *.o *~ core
