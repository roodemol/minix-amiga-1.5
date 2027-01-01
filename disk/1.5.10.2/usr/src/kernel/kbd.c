#if (MACHINE == AMIGA)
/*
 * The keyboard driver for the Amiga
 */

#include "kernel.h"
#include <minix/com.h>
#include <sgtty.h>
#include "amhardware.h"
#include "tty.h"

#define THRESHOLD	20	/* # chars to accumulate before msg */
#undef  BYTE
typedef unsigned char BYTE;

PUBLIC	int	keypad, app_mode;	/* XXX not supported yet.  */
PRIVATE	int     shift1, shift2, capslock, control;
PRIVATE	int	alt1;
				/* keep track of key status */
PRIVATE char    kbdbuf[2*MAX_OVERRUN+2];
				/* driver collects chars here */
PRIVATE message kbdmes;		/* message used for console input chars */
PRIVATE BYTE    repeatkey;	/* the last raw keycode */
PRIVATE char    asciikey[80];	/* the ascii translation of the last key */
PRIVATE int     repeattic;	/* time to next repeat */
PRIVATE int     repeat_speed;	/* initial repeattic */
PRIVATE struct minixkeymap kmap;/* the minix keymap */
#define SP_SEND 0
#define SP_REC  1
PRIVATE int     sp_sr = SP_REC;	/* am I receiving from or sending to keyboard ? */

/* Keyboard structure, 1 per virtual console. */

#define KB_IBUFSIZE	  32	/* size of keyboard input buffer */
struct kb_s {
  int minor;			/* minor number of this line (base 0) */

  char *ibuf;			/* start of input buffer */
  char *ibufend;		/* end of input buffer */
  char *iptr;			/* next free spot in input buffer */

  char ibuf1[KB_IBUFSIZE + 1];	/* 1st input buffer, guard at end */
  char ibuf2[KB_IBUFSIZE + 1];	/* 2nd input buffer (for swapping) */
};

PRIVATE struct kb_s kb_lines[NR_CONS];
#define kb_addr(n)	(&kb_lines[(n)+NR_CONS])

_PROTOTYPE (void kbdput, (void)						);

/*===========================================================================*
 *				kbdint					     *
 *===========================================================================*/
PUBLIC void kbdint()
{
  register short code, make, k;
  register int s;

  vdu_ublank();
  if (sp_sr == SP_SEND) { /* sending to (handshaking with) keyboard ? */
	sp_sr = SP_REC;     /* back to receiving */
	*CRAA = 0x80;
	return;
  }
  sp_sr = SP_SEND;        /* going to send in a 'minute' */

  s = lock();

  code = *SDRA;
  *CRAA = 0xD1;
  *SDRA = 0x00;         /* shake hands */

  /*
   * The keyboard interrupts twice per key,
   * once when depressed, once when released.
   * Filter out the latter, ignoring all but
   * the shift-type keys.
   */
  make = code & 1;     /* 1=depressed, 0=released */
  code = ~(code >> 1) & 0x7F;
  switch (code) {
  case 0x60:				/* shift key on left */
	shift1 = make; break;
  case 0x61:				/* shift key on right */
	shift2 = make; break;
  case 0x63:				/* control */
	control = make; break;
  case 0x64:				/* left alt key */
  case 0x65:				/* right alt key */
	alt1 = make; break;
  case 0x62:				/* caps lock */
	capslock = make; break;
  case 0x66:				/* left amiga key */
  case 0x67:				/* right amiga key */
	alt1 = control = make; break;
  default:				/* normal key */
	if (make == 0)
		repeattic = 0;
	else {
		repeatkey = code;
		repeattic = 18;		/* delay: 18 / HZ == 0.3 sec */
		kbdkey(code);
	}
  }
  restore(s);
}


/*==========================================================================*
 *                             kbdkey                                       *
 *==========================================================================*/
PRIVATE kbdkey(code)
register BYTE code;
{
  register int index;			/* in the ascii key block of kmap */
  register BYTE c;
  index = code;
  if (shift1 || shift2 || capslock &&	/* code is a-z */
   (code>=0x10&&code<=0x19 || code>=0x20&&code<=0x28 || code>=0x31&&code<=0x37))
	index += MAXKEY;
  if (alt1)
	index += MAXKEY<<1;
  c = kmap.ascii[index];
  if (c) {
	if (control) c &= 0x1f;
	/* Check to see if character is XOFF, to stop output. */
	if (
		(cur_cons->tty_mode & (RAW | CBREAK)) == 0
		&&
		cur_cons->tty_xoff == c
	) {
		cur_cons->tty_inhibited = STOPPED;
		return;
	}
	asciikey[0] = c;
	asciikey[1] = '\0';
	kbdput(asciikey, cur_cons->tty_line);
	return;
  }
  if (control && alt1 && code>=0x50 && code<=0x59) {
	/*
	 * ctrl & alt & function-key generates a special debugging sequence.
	 */
	if (STdebKey == 0) {	/* Test if some debug info request is pending */
		STdebKey = code - 0x50 + 1;
		tty_events += EVENT_THRESHOLD;	/* Notify TTY about request */
	}
	return;
  }
  if (alt1 && code >= 0x50 && code <= 0x4f + NR_CONS) {
	/*
	 * select another virtual console
	 */
	struct tty_struct *tp;
	tp = &tty_struct[code - 0x50];

	vduswitch(tp);
	return;
  }
  if (code >= 0x50 && code <= 0x59) {	/* function key pressed */
	index = code - 0x50;
	if (shift1 || shift2) index += 10;
	strcpy(asciikey, (long) kmap.func[index]+ (long) kmap.functext);
	kbdput(asciikey, cur_cons->tty_line);
	return;
  }
  switch (code) {
  case 0x5f:				/* Home/Clr (actually help) */
	kbdansi('H');
	if (shift1 || shift2) kbdansi('J');
	return;
  case 0x4c:				/* Up */
	kbdansi('A'); return;
  case 0x4f:				/* Left */
	kbdansi('D'); return;
  case 0x4e:				/* Right */
	kbdansi('C'); return;
  case 0x4d:				/* Down */
	kbdansi('B'); return;
  default:
	return;
  }
}


/*
 * Store the character(s) in memory
 */
PRIVATE void kbdput(str, line)
char *str;
int line;
{
  register int k;
  register BYTE c;
  register struct kb_s *kb;

  /* Store the character in memory so the TTY task can get at it later. */
  kb = kb_addr(line);
  c = *str;
  do {
	*kb->iptr = c;
	if (kb->iptr < kb->ibufend) {	/* no lock() here. already done in kbdint */
		tty_events += EVENT_THRESHOLD;	/* C doesn't guarantee atomic */
		++kb->iptr;
	}
	/* Else it doesn't fit - discard it. */
  } while (c = *(++str));
}


/*
 * Input ANSI escape sequence
 */
PRIVATE kbdansi(c)
{
  asciikey[0] = '\033';
  asciikey[1] = '[';
  asciikey[2] = c;
  asciikey[3] = '\0';
  kbdput(asciikey, cur_cons->tty_line);
}

/*===========================================================================*
 *				kb_timer				     *
 *===========================================================================*/
PUBLIC void kb_timer()
{
  register int s;

  s = lock();
  if (repeattic == 0) {
	restore(s);
	return;
  }
  if (--repeattic != 0) {
	restore(s);
	return;
  }
  kbdkey(repeatkey);
  repeattic = repeat_speed;	        /* HZ/repeat_speed keys per second */
  restore(s);
}

/*==========================================================================*
 *				kb_read					    *
 *==========================================================================*/
PUBLIC int kb_read(minor, bufindirect, odoneindirect)
int minor;
char **bufindirect;
unsigned char *odoneindirect;
{
/* Swap the keyboard input buffers, giving the old one to TTY. */

  register char *ibuf;
  register struct kb_s *kb;
  int nread;

  kb = kb_addr(minor);
  *odoneindirect = FALSE;
  if (kb->iptr == (ibuf = kb->ibuf)) return 0;
  *bufindirect = ibuf;
  lock();
  nread = kb->iptr - ibuf;
  tty_events -= nread * EVENT_THRESHOLD;
  if (ibuf == kb->ibuf1)
	ibuf = kb->ibuf2;
  else
	ibuf = kb->ibuf1;
  kb->ibufend = ibuf + KB_IBUFSIZE;
  kb->iptr = ibuf;
  unlock();
  kb->ibuf = ibuf;
  return nread;
}

/*===========================================================================*
 *				kbdinit				     	     *
 *===========================================================================*/
PUBLIC void kbdinit(minor)
int minor;
{
  register struct kb_s *kb = kb_addr(minor);

  /* Record minor number. */
  kb->minor = minor;

  /* Set up input queue. */
  kb->iptr = kb->ibuf = kb->ibuf1;
  kb->ibufend = kb->ibuf1 + KB_IBUFSIZE;
  kb->iptr = kb->ibuf1;

  /* initialize keyboard */

  repeat_speed = HZ/transdat.kbrepeat;
  kmap = transdat.mkeymap;	/* save the transfer keymap */
  enable_int(PORTS);
  enable_ciaa_int(ICRSP);
  *TALOA = 0x08;		/* set tmraa for handshaking with keyb */
  *TAHIA = 0x00;		/* to 8; (8+1)*8*2/7.09e5Hz=203 mcrsec */
  *CRAA = 0x80;			/* 50,spin,02,-,cont,pls,norm,stop */
}
#endif
