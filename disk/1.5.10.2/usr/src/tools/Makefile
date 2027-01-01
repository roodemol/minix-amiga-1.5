CFLAGS	= -O

PARTS	= ../kernel/kernel.mix ../mm/mm.mix ../fs/fs.mix init.mix menu.mix
ALL	= minix.img
LD	= /usr/lib/ld
CV	= /usr/lib/cv
l	= /usr/lib


all:	$(ALL)

cp cmp:	all

clean:
	rm -f *.o *.out *.mix *~ core build minix.img

build:	build.c getstruc.c putstruc.c outmix.h $l/crtso.o $l/libc.a $l/end.o
	cc $(CFLAGS) -DAMIGA build.c -o $@
	chmem =80000 build

minix.img:	build $(PARTS)
	./build $(PARTS) $@

init.mix:	init.o $l/head.o $l/libc.a $l/end.o
	$(LD) -c -o init.out $l/head.o init.o $l/libc.a $l/end.o
	$(CV) init.out $@
	rm -f init.out

menu.mix:	menu.o $l/head.o $l/libc.a $l/end.o
	$(LD) -c -o menu.out $l/head.o menu.o $l/libc.a $l/end.o
	$(CV) menu.out $@
	rm -f menu.out


# Dependancies follow below.
init.o : init.c /usr/include/sys/types.h /usr/include/fcntl.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/signal.h \
  /usr/include/sgtty.h /usr/include/string.h /usr/include/unistd.h \
  /usr/include/utmp.h 
menu.o : menu.c 
