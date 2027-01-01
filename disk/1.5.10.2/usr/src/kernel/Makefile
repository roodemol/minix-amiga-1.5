AS	= cc -c
LD	= /usr/lib/ld
CV	= /usr/lib/cv
l	= /usr/lib
h	= /usr/include/minix
i	= /usr/include

CFLAGS	= -O

OBJ	=  mpx.o amwini.o clock.o con.o copy68k.o dmp.o \
	   floppy.o floppy_conv.o kbd.o main.o \
	   memory.o misc.o print.o proc.o \
	   rs232.o shadow.o system.o table.o tty.o vdu.o

ALL	= kernel.mix

all:	$(ALL)

cp cmp:	all

clean:
	rm -f *.o *.out *.mix *~ core

kernel.mix:	$(OBJ) $l/libc.a $l/end.o
	$(LD) -c -o kernel.out $(OBJ) $l/libc.a $l/end.o
	$(CV) kernel.out $@
	rm -f kernel.out


# Dependancies follow below.
amwini.o : amwini.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/callnr.h /usr/include/minix/com.h \
  proc.h amhardware.h amwini.h 
clock.o : clock.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/signal.h /usr/include/minix/callnr.h \
  /usr/include/minix/com.h proc.h amhardware.h 
con.o : con.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/signal.h /usr/include/sgtty.h proc.h \
  tty.h 
copy68k.o : copy68k.s /usr/include/minix/config.h /usr/include/minix/const.h
dmp.o : dmp.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/callnr.h /usr/include/minix/com.h \
  tty.h proc.h 
floppy.o : floppy.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/callnr.h /usr/include/minix/com.h \
  proc.h amhardware.h 
floppy_conv.o : floppy_conv.s
kbd.o : kbd.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/com.h /usr/include/sgtty.h \
  amhardware.h tty.h 
main.o : main.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/signal.h /usr/include/minix/callnr.h \
  /usr/include/minix/com.h proc.h tty.h amhardware.h 
memory.o : memory.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/callnr.h /usr/include/minix/com.h 
misc.o : misc.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/com.h 
mpx.o : mpx.s /usr/include/minix/config.h /usr/include/minix/amtransfer.h \
  const.h
print.o : print.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/callnr.h /usr/include/minix/com.h \
  proc.h amhardware.h 
proc.o : proc.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/callnr.h /usr/include/minix/com.h \
  proc.h 
rs232.o : rs232.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/sgtty.h tty.h amhardware.h 
shadow.o : shadow.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/callnr.h /usr/include/minix/com.h \
  proc.h 
system.o : system.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/signal.h /usr/include/minix/boot.h \
  /usr/include/minix/callnr.h /usr/include/minix/com.h proc.h amhardware.h 
table.o : table.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/com.h proc.h tty.h 
tty.o : tty.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/sgtty.h /usr/include/signal.h \
  /usr/include/minix/callnr.h /usr/include/minix/com.h proc.h tty.h 
vdu.o : vdu.c kernel.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/minix/amtransfer.h /usr/include/sys/types.h \
  /usr/include/ansi.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/sgtty.h amhardware.h tty.h 
