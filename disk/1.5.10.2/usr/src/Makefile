ALL=	kernel mm fs tools

all: minix.img

minix.img:
	@for i in $(ALL); do echo "building $$i"; cd $$i; make; cd ..; done

clean:
	@for i in $(ALL); do echo "cleaning $$i"; cd $$i; make clean; cd ..; done

floppy:
	@for i in $(ALL); do echo "building $$i"; cd $$i; make; cd ..; done; \
	echo "toswrite dd0 minix.img <tools/minix.img"; \
	toswrite dd0 minix.img <tools/minix.img
