CFLAGS	= -O

LD	= /usr/lib/ld
CV	= /usr/lib/cv
l	= /usr/lib
i	= /usr/include


OBJ	= main.o open.o read.o write.o pipe.o device.o \
	  path.o mount.o link.o super.o inode.o cache.o filedes.o \
	  stadir.o protect.o time.o misc.o utility.o table.o putc.o
ALL	= fs.mix

all:	$(ALL)

cp cmp:	all

clean:
	rm -f *.o *.out *.mix *~ core

fs.mix:	$(OBJ) $l/head.o $l/libc.a $l/end.o
	$(LD) -c -o fs.out $l/head.o $(OBJ) $l/libc.a $l/end.o
	$(CV) fs.out $@
	rm -f fs.out


# Dependancies follow below.
cache.o : cache.c fs.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/com.h /usr/include/minix/boot.h \
  buf.h file.h fproc.h inode.h super.h 
device.o : device.c fs.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/com.h dev.h file.h fproc.h inode.h \
  param.h 
filedes.o : filedes.c fs.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h file.h fproc.h inode.h 
inode.o : inode.c fs.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/sys/stat.h /usr/include/ansi.h \
  /usr/include/minix/boot.h buf.h file.h fproc.h inode.h super.h 
link.o : link.c fs.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h /usr/include/sys/stat.h \
  /usr/include/ansi.h /usr/include/string.h /usr/include/minix/callnr.h buf.h \
  file.h fproc.h inode.h param.h 
main.o : main.c fs.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h \
  /usr/include/minix/callnr.h /usr/include/minix/com.h \
  /usr/include/minix/boot.h buf.h file.h fproc.h inode.h param.h super.h \
  dev.h 
misc.o : misc.c fs.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h /usr/include/fcntl.h \
  /usr/include/ansi.h /usr/include/minix/callnr.h /usr/include/minix/com.h \
  /usr/include/minix/boot.h buf.h file.h fproc.h inode.h param.h super.h 
mount.o : mount.c fs.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/sys/stat.h /usr/include/ansi.h buf.h \
  file.h fproc.h inode.h param.h super.h 
open.o : open.c fs.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h \
  /usr/include/minix/callnr.h /usr/include/sys/stat.h /usr/include/ansi.h \
  /usr/include/fcntl.h buf.h file.h fproc.h inode.h param.h 
path.o : path.c fs.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h /usr/include/string.h \
  /usr/include/ansi.h /usr/include/minix/callnr.h buf.h file.h fproc.h \
  inode.h super.h 
pipe.o : pipe.c fs.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h /usr/include/fcntl.h \
  /usr/include/ansi.h /usr/include/signal.h /usr/include/minix/callnr.h \
  /usr/include/minix/com.h dev.h file.h fproc.h inode.h param.h 
protect.o : protect.c fs.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h buf.h file.h fproc.h inode.h param.h super.h 
putc.o : putc.c fs.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h /usr/include/minix/com.h 
read.o : read.c fs.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h /usr/include/fcntl.h \
  /usr/include/ansi.h /usr/include/minix/com.h buf.h file.h fproc.h inode.h \
  param.h super.h 
stadir.o : stadir.c fs.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/sys/stat.h /usr/include/ansi.h file.h \
  fproc.h inode.h param.h 
super.o : super.c fs.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/boot.h buf.h inode.h super.h 
table.o : table.c fs.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/sys/stat.h /usr/include/ansi.h \
  /usr/include/minix/callnr.h /usr/include/minix/com.h buf.h dev.h file.h \
  fproc.h inode.h super.h 
time.o : time.c fs.h /usr/include/minix/config.h /usr/include/minix/const.h \
  /usr/include/minix/type.h /usr/include/sys/types.h /usr/include/limits.h \
  /usr/include/errno.h const.h type.h proto.h glo.h \
  /usr/include/minix/callnr.h /usr/include/minix/com.h file.h fproc.h inode.h \
  param.h 
utility.o : utility.c fs.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h /usr/include/minix/com.h /usr/include/minix/boot.h \
  buf.h file.h fproc.h inode.h param.h super.h 
write.o : write.c fs.h /usr/include/minix/config.h \
  /usr/include/minix/const.h /usr/include/minix/type.h \
  /usr/include/sys/types.h /usr/include/limits.h /usr/include/errno.h const.h \
  type.h proto.h glo.h buf.h file.h fproc.h inode.h super.h 
