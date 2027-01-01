/* Copyright 1990, 1991 by Prentice Hall			       */
/* transfer.h - defines the struct transferdata that is used to        */
/* transport data from the loader to minix                             */
/* there are 2 copies of this file, they should always be identical!   */
/* on the AmigaDos side this file is amtransfer.h, part of the loader  */
/* source, the full path is probably boot:src/minix/amtransfer.h       */
/* on the minix side this file is /usr/include/minix/amtransfer.h      */
/* warning: if you change the offset (position) of any of the fields   */
/* in the struct transferdata you will probably have to change some    */
/* of the code in boot:src/minix/loaderasm.s as well.                  */
/* 3 Jun 1991 */

#define TRANSDAT_VERSION 3	/* increase this if the new transferdata
				 * structure is incompatible with the 
				 * previous one
				 */

#ifndef MPX			/* mpx.s doesn't want to see the rest */

#define MAXKEY     0x60         /* highest 'normal' keycode +1 */
#define NCONFDEVS  8            /* maximum number of ConfDev structures passed
                                 * to minix */
#define NUMMEMLIST 16		/* max nr of merged mem chunks */
#define MEMCHUNKSZ (256L*1024L) /* presumed minimum size and */
                                /* alignment of memory chunks */
#define ENDOFMEM   (256L*1024L*1024L) /* ram at or above this address */
                                /* is not used by minix */
#define MLROUTINESZ 1000

#define MAXSYSALLOC (200L*1024L) /* maximum amount of memory that can be
				  * allocated savely by lowering the pointer
				  * in $0004 (sysallocend), allocate more
				  * than this and the kernel image or 
				  * transdat might be overwritten
				  */
#define FONTLOCHAR 32		/* first character stored in fontdata */
#define NFONTCHARS (256-FONTLOCHAR) /* number of font characters stored in fontdata */
#define FONTHEIGHT 8		/* number of bytes per font character */

#define M_ANY	 0L
#define M_CHIP	 1L
#define M_FAST	 2L
#define M_FAST32 3L

struct minixkeymap {            /* used to convert raw keycodes to ascii   */
    char ascii[4*MAXKEY];       /* from 0*MAXKEY: no qualifiers depressed  */
                                /* from 1*MAXKEY: only shift depressed     */
                                /* from 2*MAXKEY: only alt depressed       */
                                /* from 3*MAXKEY: only shift & alt pressed */
    char *func[20];             /* from  0: only functionkey depressed     */
                                /* from 10: shift and functionkey pressed  */
                                /* these addresses are relative to functext*/
    char functext[400];         /* the text for the functionkeys           */
};

struct minixconfdev {
    unsigned char  flags;
    unsigned char  pad;
    unsigned char  rom_type;
    unsigned char  rom_product;
    unsigned char  rom_flags;
    unsigned char  rom_reserved03;
    unsigned short rom_manufacturer;
    unsigned long  rom_serialnumber;
    unsigned short rom_initdiagvec;
    unsigned char  rom_reserved0c;
    unsigned char  rom_reserved0d;
    unsigned char  rom_reserved0e;
    unsigned char  rom_reserved0f;
    void           *boardaddr;
    void           *boardsize;
    unsigned short slotaddr;
    unsigned short slotsize;
    void           *driver;
    unsigned long  unused0;
    unsigned long  unused1;
    unsigned long  unused2;
    unsigned long  unused3;
};

/* the int type should not be used in the struct below! */
struct transferdata {
    long loadkernel;		/* where the kernel is loaded		*/
    long runkernel;		/* where the kernel will be moved	*/
    long runaddress;		/* the actual address to run kernel	*/
    long kernelsz;		/* the kernel image size		*/
    char mlroutine[MLROUTINESZ];    /* routine that will move kernel	*/
    long transmemlist[NUMMEMLIST];  /* list to store memchunks		*/
    long memsizes[NUMMEMLIST];  /* memsizes[i] is the size of the chunk */
				/* starting at transmemlist[i]		*/
    long memtypes[NUMMEMLIST];  /* memtypes[i] is the type of the chunk */
				/* starting at transmemlist[i]		*/
    short numintranslist;	/* nr of used slots in list		*/
    struct minixkeymap mkeymap; /* to convert scancodes to ascii	*/
    struct minixconfdev mconfdevs[NCONFDEVS]; /* the information from	*/
				/* the expansion.library configdev list */
    short nconfdevs;		/* actual number of mconfdevs		*/
    short scsidevpresent;	/* boolean: was there a scsi.device?	*/
    char fontdata[NFONTCHARS*FONTHEIGHT]; /* the font image data	*/
    long debug;			/* -d option				*/
    long dbval[4];		/* -db[0-3] option			*/
    void *hdc;			/* -hdc option				*/
    short kbrepeat;		/* keyboard repeat speed		*/
    long seekrate;		/* floppydrive seekrate			*/
    long eclockfreq;		/* e clock frequency			*/
    short cpu_type;		/* eg. 2 means 68020			*/
    short mmu_type;		/* eg. 3 means builtin in 68030		*/
    short fpu_type;		/* eg. 1 means 68881			*/
    long systemtime;		/* result of time()			*/
};

#endif /* !MPX */
