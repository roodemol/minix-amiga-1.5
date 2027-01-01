CFLAGS	= -O

LD	= /usr/lib/ld
CV	= /usr/lib/cv
l	= /usr/lib
i	= /usr/include


OBJ	= main.o forkexit.o break.o exec.o signal.o getset.o \
	  alloc.o utility.o table.o putc.o trace.o
ALL	= mm.mix

all:	$(ALL)

cp cmp:	all

clean:
	rm -f *.o *.out *.mix *~ core

clobber:
	rm -f $(ALL) mm.out

mm.mix:	$(OBJ) $l/head.o $l/libc.a $l/end.o
	$(LD) -c -o mm.out $l/head.o $(OBJ) $l/libc.a $l/end.o
	$(CV) mm.out $@
	rm -f mm.out

# Dependancies follow below.
alloc.o : alloc.c mm.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h 
break.o : break.c mm.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/signal.h /usr/include/ansi.h mproc.h \
  param.h 
exec.o : exec.c mm.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h /usr/include/sys/stat.h \
  /usr/include/ansi.h /usr/include/minix/callnr.h mproc.h param.h 
forkexit.o : forkexit.c mm.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/callnr.h mproc.h param.h 
getset.o : getset.c mm.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/callnr.h mproc.h param.h 
main.o : main.c mm.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h \
  /usr/include/minix/callnr.h /usr/include/minix/com.h mproc.h param.h 
putc.o : putc.c mm.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h /usr/include/minix/com.h 
signal.o : signal.c mm.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/sys/stat.h /usr/include/ansi.h \
  /usr/include/signal.h /usr/include/minix/callnr.h /usr/include/minix/com.h \
  mproc.h param.h 
table.o : table.c mm.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/callnr.h mproc.h param.h 
trace.o : trace.c mm.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/signal.h /usr/include/ansi.h mproc.h \
  param.h 
utility.o : utility.c mm.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/sys/stat.h /usr/include/ansi.h \
  /usr/include/minix/callnr.h /usr/include/minix/com.h mproc.h 
