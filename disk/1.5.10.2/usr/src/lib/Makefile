# Makefile for the Minix C library

CHIP	= M68000
# choose one of the LIBORDER files, dependent on whether you want to
# use the C or assembly string functions.  Also choose STRING
# accordingly.
#ORDER	= LIBORDER.C
#STRING	=
ORDER	= LIBORDER.ASS
STRING	= string.68k
AR	= ar
ARFLAGS	= r

SUB	= ansi posix other $(CHIP) $(STRING)
OBJ	= head.o crtso.o end.o
LIB	= libc.a

# Dirctory librarys should go when installed.
LIBDIR	= /usr/lib

ALL	= $(OBJ) $(LIB)

all:	sub $(ALL)

sub:
	for i in $(SUB); do cd $$i; make all; cd ..; done

$(LIB):	$(SUB) $(ORDER)
	rm -f $(LIB)
	while read x; do $(AR) $(ARFLAGS) $(LIB) $$x; done < $(ORDER)

$(OBJ):
	cd $(CHIP); $(MAKE) $@; cp $@ ..

install: $(LIB)
	for i in $(LIB); do cp $$i $(LIBDIR)/$$i;\
	chown bin.bin $(LIBDIR)/$$i; chmod 755 $(LIBDIR)/$$i; done

clean:
	rm -f *.o *~ core $(LIB)
	for i in $(SUB); do cd $$i; make $@; cd ..; done
