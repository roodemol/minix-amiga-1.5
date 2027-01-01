#if (MACHINE == AMIGA)
/* The video driver for the Amiga.

   This driver deals with multiple consoles and parameter passing through tp. 
   However the tty struct fields row and column are not maintained.  The
   character attributes BOLD, UNDERLINE and REVERSE are supported.  Scrolling
   is fast because only bitmap pointers are moved around now and not the
   actual data.  A screen blanker is here as well as cursor blinking.  Also
   the vt100 compatibility has been improved, f.e. cursor on/off (DECTCEM) is
   supported now.                                       - Michael Brouwer  */

#include "kernel.h"
#include <sgtty.h>
#include "amhardware.h"
#include "tty.h"

/* Character attributes.  */
#define NORMAL		0
#define REVERSE		(1<<0)
#define UNDERLINE	(1<<1)
#define BOLD		(1<<2)

#define RGB_BLACK	0x0000
#define RGB_RED		0x0f00
#define RGB_GREEN	0x00f0
#define RGB_YELLOW	0x0ff0
#define RGB_BLUE	0x000f
#define RGB_MAGENTA	0x0f0f
#define RGB_CYAN	0x00ff
#define RGB_WHITE	0x0fff
#define RGB_LGREY	0x0ccc
#define RGB_DGREY	0x0444

#define NCOL            80      /* characters on a row */
#define PIX_LIN         640     /* pixels per video line */
#define PIX_CHR         8       /* pixels in char (width) */
#define BYT_LIN         80      /* bytes in video line */
#define BYTR            640     /* bytes per text line */
#define FONTH           8       /* 8 videolines per text line */
#define SPRITESZ	16	/* height of cursor sprite */

#ifdef PAL_SCREEN
#define VIDEORAM        20480L  /* size of video ram */
#define LIN_SCR         256     /* video lines on screen */
#define NROW            32      /* 32 lines of text onscreen */
#else
#define VIDEORAM        16000L  /* size of video ram */
#define LIN_SCR         200     /* video lines on screen */
#define NROW            25      /* 25 lines of text onscreen */
#endif PAL_SCREEN

/* Defines for cursor blink.  */
#define ON_TIME		40		/* 1/2 seconds on */
#define OFF_TIME	20		/* 1/4 seconds off */

#define CURSORON	blinkcount = ON_TIME;			\
			blinkstate = TRUE;			\
			*sprh=(u_long)spritemem/0x10000;	\
			*sprl=(u_long)spritemem%0x10000

#define CURSOROFF	blinkcount = OFF_TIME;			\
			blinkstate = FALSE;			\
			*sprh=(u_long)nospritemem/0x10000;	\
			*sprl=(u_long)nospritemem%0x10000

/* Marcro to turn off waring bar at the top and bottom of the screen.  */
#define BAROFF		*bar[0] = *bar[2] = *color[0];	\
			barstate = FALSE

/* Marcro to turn on waring bar at the top and bottom of the screen.  */
#define BARON		*bar[0] = *bar[2] = (~*color[0]) & 0x0fff;	\
			barstate = TRUE

/* Local variable for macro BORDER.  */
unsigned	short _s_;

/* Macro to set color register 0 and make invert color of a thin line above
   and below the text window if bar is true.  */
#define BORDER(x)	_s_ = x;				\
			*color[0] = *bar[1] = *bar[3] = (_s_);	\
			if (barstate)				\
			*bar[0] = *bar[2] = (~(_s_)) & 0x0fff;	\
			else					\
			*bar[0] = *bar[2] = (_s_)

/* Below the number of colors memorized by the virterm struct is defined. 
   This should be increased if someone adds support for more sprites or more
   than sixteen colours.  */
#define NRCLRS		18	/* number of colors to keep track of */

/* Structure to keep data about virtual consoles in.  Each virtual console has
   its own screen ram, color table, keyboard setting etc.  Exchanging the
   currently displayed virtual console just requires a reprogramming of the
   video controller with the new data from virterm, as well as setting some
   variables for the keyboard driver.  */
PRIVATE struct virterm {
		/* vdu hardware controller data */
	u_short	color[NRCLRS];	/* screen colors */
	u_long  vram;		/* base address of bitmap */
	u_long  VRAM[NROW];	/* array of VRAM pointers, one for each line */
		/* terminal output state */
	int	ccol;           /* current char column */
	int     crow;           /* current char row */
	char    attr;           /* current attribute byte */
	char    vbuf[20];       /* partial escape sequence */
	char    *next;          /* next char in vbuf[] */
	int	active;		/* is terminal displayed now */
	int	wrap;		/* to wrap or not to wrap */
	int	tcem;		/* text cursor enable */
		/* saved state (used by DECSC and DECRC) */
	char    savattr;        /* saved attribute byte */
	int     savccol;        /* saved char column */
	int     savcrow;        /* saved char row */
	int	savwrap;
		/* terminal input state */
	int	vkeypad;	/* keyboard keypad state */
	int	vapmode;	/* keyboard cursor state */
} virterm[NR_CONS];

/* This is a pointer to the currently displayed virtual console device.  The
   keyboard driver needs to know to which tty it must deliver keys from the
   keyboard.  Moreover the kernel sometimes needs to output some text.  This
   should go to the current console device, since things may block after text
   output.  */
PUBLIC struct tty_struct *cur_cons = &tty_struct[0];

/* Global variables used by vdu.c.  */
PRIVATE ptr_t fontbase;		/* start of fontdata in rom */
PRIVATE long debuglvl;          /* debugging level you told to the loader */
PRIVATE u_long *spritemem;	/* cursorsprite data */
PRIVATE u_long *nospritemem;	/* data for other sprites */
PRIVATE u_long *coplistmem;	/* copperlist */
PRIVATE u_short *coph[NROW];	/* pointer to bitmappointers in copperlist */
PRIVATE u_short *copl[NROW];
PRIVATE u_short *color[NRCLRS], *sprh, *sprl, *bar[4];
PRIVATE u_short	bplcon0;	/* bitplane control register value */
PRIVATE int blinkcount = ON_TIME;
PRIVATE int blinkstate = TRUE;
PRIVATE int barstate = FALSE;	/* Show a bar if there is console output.  */

/* Forward declarations for internal procedures.  */
FORWARD _PROTOTYPE( void vduansi, (struct tty_struct *tp,
				   struct virterm *v, int c)		);
FORWARD _PROTOTYPE( void vdu_char, (struct tty_struct *tp,
				    struct virterm *v, int c)		);
FORWARD _PROTOTYPE( void vductrl, (struct tty_struct *tp,
				   struct virterm *v, int c)		);
FORWARD _PROTOTYPE( void vduesc, (struct tty_struct *tp,
				  struct virterm *v, int c)		);
FORWARD _PROTOTYPE( int vduparam, (struct virterm *v)			);
/* character printing and cursor management */
FORWARD _PROTOTYPE( void paint, (struct virterm *v, int c)		);
FORWARD _PROTOTYPE( void vducursor, (struct virterm *v)			);
/* screen modifications apart from char printing */
FORWARD _PROTOTYPE( void clrchar, (struct virterm *v, int r, int c)	);
FORWARD _PROTOTYPE( void clrline, (struct virterm *v, int r)		);
FORWARD _PROTOTYPE( void clrarea, (struct virterm *v,
				   int rl, int cl, int ru, int cu)	);
FORWARD _PROTOTYPE( void clrlines, (struct virterm *v, int r, int n)	);
FORWARD _PROTOTYPE( void clrchars, (struct virterm *v, int r, int c, int n) );
FORWARD _PROTOTYPE( void cpychar, (struct virterm *v,
				   int r1, int c1, int r2, int c2)			);
FORWARD _PROTOTYPE( void scroll_up, (struct virterm *v)			);
FORWARD _PROTOTYPE( void scroll_down, (struct virterm *v)		);
FORWARD _PROTOTYPE( void wrap, (struct virterm *v)			);
/* miscellanious */
FORWARD _PROTOTYPE( void beepinit, (void)				);
FORWARD _PROTOTYPE( void beepon, (void)					);
FORWARD _PROTOTYPE( void initcopper, (struct virterm *v)			);
FORWARD _PROTOTYPE( void initvducursor, (void)				);
FORWARD _PROTOTYPE( void initvdu, (struct virterm *v)			);
FORWARD _PROTOTYPE( void updatecop, (struct virterm *v)			);
FORWARD _PROTOTYPE( void vdufade, (int level)				);

/* Copy as much data as possible to the output queue, then start I/O.  On
   memory-mapped terminals, such as the IBM console, the I/O will also be
   finished, and the counts updated.  Keep repeating until all I/O done or
   output is suspended.  */
PUBLIC void console(tp)
register struct tty_struct *tp;	/* tells which terminal is to be used */
{
  register struct virterm *v = &virterm[tp->tty_line + NR_CONS];
  int count = 0;
  char *charptr = (char *)tp->tty_phys;

  if (v->active && v->tcem) {
	CURSOROFF;
  }
  while (tp->tty_outleft > 0 && tp->tty_inhibited == RUNNING) {
	register char c = *charptr++;

/* Treat normal characters, with all attributes off, as a special case.  This
   speeds up the console output for the most common case.  */
	if (v->attr == NORMAL && c != 0x7f &&
	    (c & 0340) != 0 && v->next == 0) {
	register char *vp;			/* ptr into video memory */
	register char *fp;			/* ptr into font */
	register long bytlin = BYT_LIN;		/* bytes per video line */

	if (v->ccol == NCOL) wrap(v);
	vp = (char *)(v->VRAM[v->crow] + v->ccol);
	fp = (char *)fontbase + (c<<3);
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	*vp = *fp;
	(v->ccol)++;
	} else {
		vdu_char(tp, v, c);	/* write 1 byte to terminal */
	}
	count++;
	tp->tty_outleft--;	/* decrement count */
  }
  if (v->active) {
	vdu_ublank ();
	if (v->tcem)
		vducursor (v);
  }

  /* Update terminal data structure.  */
  tp->tty_phys += count;	/* advance physical data pointer */
  tp->tty_cum += count;		/* number of characters printed */

  /* If all data has been copied to the terminal, send the reply.  */
  if (tp->tty_outleft == 0)
	finish(tp, tp->tty_cum);
}

/* Front end for vdu_char.  */
PUBLIC void out_char(tp, c)
struct tty_struct *tp;	/* virtual terminal to use */
char c;			/* character to be output */
{
  struct virterm *v = &virterm[tp->tty_line + NR_CONS];
  vdu_char(tp, v, c);
  if (v->active) {
	vdu_ublank ();
	if (v->tcem)
		vducursor (v);
  }
}

/* Output a character to the console.  Called only by kernel putc.  */
PUBLIC void con_out_char(c)
char c;
{
  struct tty_struct *tp = &tty_struct[0]; 
  struct virterm *v = &virterm[tp->tty_line + NR_CONS];
  vdu_char(tp, v, c);
  if (v->active) {
	vdu_ublank ();
	if (v->tcem)
		vducursor (v);
  } else {
	BARON;
  }
}

/* Send a character to the VDU, collecting escape sequences.  */
PRIVATE void vdu_char(tp, v, c)
register struct tty_struct *tp;
register struct virterm *v;
register char c;
{
  if (c == 0x7F)
	return;
  if ((c & 0340) == 0) {
	/* Process a control character.  */
	vductrl(tp, v, c);
	return;
  }
  if (v->next == 0) {
	/* Output a normal character to VDU.  */
	paint(v, c);
	return;
  }
  if (v->next == v->vbuf && c == '[') {
	/* Process the first char of an ANSI sequence.  */
	*v->next++ = (char)c;
	return;
  }
  if (c >= 060 && (v->next == v->vbuf || v->vbuf[0] != '[')) {
	/* Process last char of a non-ANSI escape sequence.  */
	vduesc(tp, v, c);
	v->next = 0;
	return;
  }
  if (c >= 0100) {
	/* Process last char of an ANSI escape sequence.  */
	vduansi(tp, v, c);
	v->next = 0;
	return;
  }
  /* Process char in an ANSI escape sequence.  */
  *v->next = (char)c;
  if (v->next < &v->vbuf[sizeof(v->vbuf)])
	v->next++;
}

/* Process a control character.  */
PRIVATE void vductrl(tp, v, c)
register struct tty_struct *tp;
register struct virterm *v;
char c;
{
  register i;
  
  switch (c) {
  case 007: /* BEL */
	beepon(); return;
  case 010: /* BS */
	if (v->ccol > 0) (v->ccol)--; return;
  case 011: /* HT */
	do
		if ((tp->tty_mode & XTABS) == XTABS)
			out_char(tp, ' ');
		else {
			if (v->ccol == NCOL) wrap(v);
			(v->ccol)++;
		}
	while (v->ccol & TAB_MASK);
	return;
  case 012: /* LF */
	if (tp->tty_mode & CRMOD)
		out_char(tp, '\r');
  case 013: /* VT */
  case 014: /* FF */
	while ( !(*PRAA & (1<<FIR0)));
				/* Left mouse button disables scrolling.  */
	if (v->crow == NROW - 1) {
		scroll_up(v);
	} else
		v->crow += 1;
	return;
  case 015: /* CR */
	v->ccol = 0;
	return;
  case 030: /* CAN */
  case 032: /* SUB */
	v->next = 0;
	/* no error char */
	return;
  case 033: /* ESC */
	v->next = v->vbuf;
	return;
  default:
	return;
  }
}

/* Execute ANSI escape sequence.  */
PRIVATE void vduansi(tp, v, c)
register struct tty_struct *tp;
register struct virterm *v;
char c;
{
  register int i,j;
  u_long x;

  if (v->next >= &v->vbuf[sizeof(v->vbuf)])
	return;
  *v->next = 0;
  v->next = &v->vbuf[1];
  j = vduparam(v);
  if ((i = j) <= 0)
	i = 1;
  switch (c) {
  case 'A': /* CUU: cursor up */
	if ((i = v->crow - i) < 0)
		i = 0;
	v->crow = i;
	return;
  case 'B': /* CUD: cursor down */
	if ((i += v->crow) >= NROW)
		i = NROW-1;
	v->crow = i;
	return;
  case 'C': /* CUF: cursor forward */
	if ((i += v->ccol) >= NCOL)
		i = NCOL-1;
	v->ccol = i;
	return;
  case 'D': /* CUB: cursor backward */
	if ((i = v->ccol - i) < 0)
		i = 0;
	v->ccol = i;
	return;
  case 'H': /* CUP: cursor position */
  case 'f': /* HVP: horizontal and vertical position */
	j = vduparam(v);
	if (i <= 0)
		i = 1;
	if (j <= 0)
		j = 1;
	if (i > NROW)
		i = NROW;
	if (j > NCOL)
		j = NCOL;
	v->crow = i - 1;
	v->ccol = j - 1;
	return;
  case 'J': /* ED: erase in display */
	if (j <= 0)
		clrarea(v,v->crow, v->ccol, NROW-1, NCOL-1);
	else if (j == 1)
		clrarea(v,0, 0, v->crow, v->ccol);
	else if (j == 2)
		clrarea(v,0, 0, NROW-1, NCOL-1);
	return;
  case 'K': /* EL: erase in line */
	if (j <= 0)
		clrarea(v,v->crow, v->ccol, v->crow, NCOL-1);
	else if (j == 1)
		clrarea(v,v->crow, 0, v->crow, v->ccol);
	else if (j == 2)
		clrarea(v,v->crow, 0, v->crow, NCOL-1);
	return;
#if (CHIP != M68000)
#ifdef NEEDED
  case 'n': /* DSR: device status report */
	if (i == 6)
		kbdinput("\033[%d;%dR", v->crow+1, v->ccol+1);
	return;
#endif /* NEEDED */
#endif
  case 'm': /* SGR: set graphic rendition */
	do {
		static colors[] = {
			RGB_BLACK,
			RGB_RED,
			RGB_GREEN,
			RGB_YELLOW,
			RGB_BLUE,
			RGB_MAGENTA,
			RGB_CYAN,
			RGB_WHITE,
			RGB_LGREY,
			RGB_DGREY,
		};

		if (j <= 0)
			v->attr &= ~0x0f;
		else if (j == 1)
			v->attr |= BOLD;
		else if (j == 21)
			v->attr &= ~BOLD;
		else if (j == 4)
			v->attr |= UNDERLINE;
		else if (j == 24)
			v->attr &= ~UNDERLINE;
		else if (j == 7)
			v->attr |= REVERSE;
		else if (j == 27)
			v->attr &= ~REVERSE;
		else if (j >= 30 && j <= 39) {
			v->color[1] = colors[j - 30];
			if (v->active)
				*color[1] = v->color[1];
		}
		else if (j >= 40 && j <= 49) {
			v->color[0] = colors[j - 40];
			if (v->active) {
				BORDER (v->color[0]);
			}
		}
	} while ((j = vduparam(v)) >= 0);
	return;
  case 'L': /* IL: insert line */
	if (i > NROW - v->crow)
		i = NROW - v->crow;
	x = v->VRAM[NROW - 1];
	for (j = NROW-1; j >= v->crow+i; j--) {
		v->VRAM[j] = v->VRAM[j - i];
	}
	v->VRAM[j-i+1] = x;
	if (v->active)
		updatecop(v);
	while (--i >= 0)
		clrline(v,j--);
	return;
  case 'M': /* DL: delete line */
	if (i > NROW - v->crow)
		i = NROW - v->crow;
	x = v->VRAM[v->crow];
	for (j = v->crow; j < NROW-i; j++) {
		v->VRAM[j] = v->VRAM[j + i];
	}
	v->VRAM[j+i-1] = x;
	if (v->active)
		updatecop(v);
	while (--i >= 0)
		clrline(v,j++);
	return;
  case '@': /* ICH: insert char */
	j = NCOL - v->ccol;
	if (i > j)
		i = j;
	j -= i;
	while (--j >= 0)
		cpychar(v, v->crow, v->ccol + j, v->crow, v->ccol + j + i);
	clrarea(v, v->crow, v->ccol, v->crow, v->ccol + i - 1);
	return;
  case 'P': /* DCH: delete char */
	j = NCOL - v->ccol;
	if (i > j)
		i = j;
	j -= i;
	while (--j >= 0)
		cpychar(v, v->crow, NCOL-1 - j, v->crow, NCOL-1 - j - i);
	clrarea(v, v->crow, NCOL - i, v->crow, NCOL-1);
	return;
  case 'l': /* RM: reset mode */
  case 'h': /* SM: set mode */
	if (*v->next == '?') /* DEC private modes */
	{
		v->next++;
		j = vduparam(v);
		if (j == 1)		/* DECCKM: select keypad
					   application mode.  */
		{
			v->vapmode = c == 'h';
			if (v->active)
				app_mode = v->vapmode;
		}
		else if (j == 5)	/* DECSCNM: Screen normal or
					   inverse.  */
		{
			v->color[0] =
				c == 'l' ? RGB_BLACK : RGB_WHITE;
			v->color[1] =
				c == 'l' ? RGB_WHITE : RGB_BLACK;
			if (v->active) {
				BORDER (v->color[0]);
				*color[1] = v->color[1];
			}
		}
		else if (j == 7)	/* DECAWM: auto wrap mode.  */
			v->wrap = c == 'h';
		else if (j == 25)	/* DECTCEM: text cursor enable.  */
		{
			v->tcem = c == 'h';
			if (v->active)
				if (v->tcem)
					vducursor(v);
				else {
					CURSOROFF;
					blinkcount = 0;
				}
		}
	}
	return;
  case '~':  /* Non standard!  */
	/* This AmigaMINIX specific escape sequence, handles the
	   following escape sequence:
	     CSI l;a;m;r;g;b '~'
	   where
	     if l present:
		ignore (ST specific was switch from 25 to 50 lines).
		maybe later support interlace screens  XXX
	     if a present:
		low 4 bits are attribute byte value (see paint())
	     if m present:
		interpret r;g;b as colors for map register m
		only assign color if r, g or b present.  */
	j = vduparam(v);
	if (j >= 0)
		v->attr = j & 0x0F;
	j = vduparam(v);
	if (j >= 0) {
		register unsigned short tmp_color;
		unsigned short w;
		j %= NRCLRS;
		w = vduparam(v);
		if (w >= 0)
			tmp_color = (w & 0xf) << 8;
		w = vduparam(v);
		if (w >= 0)
			tmp_color |= (w & 0xf) << 4;
		w = vduparam(v);
		if (w >= 0)
			tmp_color |= w & 0xf;
		v->color[j] = tmp_color;
		if (v->active)
			if (j)
				*color[j] = tmp_color;
			else {
				BORDER (tmp_color);
			}
	}
	return;
  default:
	return;
  }
}

/* Execute non-ANSI escape sequence.  */
PRIVATE void vduesc(tp, v, c)
register struct tty_struct *tp;
register struct virterm *v;
char c;
{
  register i,j;

  if (v->next >= &v->vbuf[sizeof(v->vbuf)-1])
	return;
  *v->next = (char)c;
  switch (v->vbuf[0]) {
  case '8': /* DECRC: restore cursor */
	v->crow = v->savccol;
	v->ccol = v->savcrow;
	v->attr = v->savattr;
	v->wrap = v->savwrap;
	return;
  case '7': /* DECSC: save cursor */
	v->savccol = v->ccol;
	v->savcrow = v->crow;
	v->savattr = v->attr;
	v->savwrap = v->wrap;
	return;
  case '=': /* DECKPAM: keypad application mode */ 
	v->vkeypad = TRUE;
	if (v->active)
		keypad = v->vkeypad;
	return;
  case '>': /* DECKPNM: keypad numeric mode */ 
	v->vkeypad = FALSE;
	if (v->active)
		keypad = v->vkeypad;
	return;
  case 'E': /* NEL: next line */
	vductrl(tp, v, 015);
	/* fall through */
  case 'D': /* IND: index */
	vductrl(tp, v, 012);
	return;
  case 'M': /* RI: reverse index */
	if (v->crow == 0) {
		scroll_down(v);
	} else
		(v->crow)--;
	return;
  case 'c': /* RIS: reset to initial state */
	vduinit(tp);
	return;
  default:
	return;
  }
}

/* Compute next parameter out of ANSI sequence.  */
PRIVATE int vduparam(v)
register struct virterm *v;
{
  register c;
  register i;

  i = -1;
  c = *v->next++;
  if (c >= '0' && c <= '9') {
	i = 0;
	do {
		i *= 10;
		i += (c - '0');
		c = *v->next++;
	} while (c >= '0' && c <= '9');
  }
  if (c != ';')
	v->next--;
  return(i);
}


/* Copy char from (row1,column1) to (row2,column2).  */
PRIVATE void cpychar(v, r1, c1, r2, c2)
register struct virterm *v;
{
  register char *src;           /* ptr into video memory */
  register char *dst;           /* ptr into video memory */
  register nl;                  /* scan lines per char */
  register bl;                  /* bytes per scan line */

  bl = BYT_LIN;
  src = (char *)(v->VRAM[r1] + c1);
  dst = (char *)(v->VRAM[r2] + c2);
  nl = FONTH;

  do {
	*dst = *src;
	src += bl;
	dst += bl;
  } while (--nl != 0);
}

/* Clear part of screen between two points inclusive.  */
PRIVATE void clrarea(v, r1, c1, r2, c2)
register struct virterm *v;
{
  if (++c2 == NCOL) {
	c2 = 0;
	r2++;
  }
  if (c1 > 0 && r1 < r2) {
	do
		clrchar(v, r1, c1);
	while (++c1 < NCOL);
	c1 = 0;
	r1++;
  }
  while (r1 < r2)
	clrline(v, r1++);
  while (c1 < c2)
	clrchar(v, r1, c1++);
}

/* Clear line r.  */
PRIVATE void clrline(v, r)
register struct virterm *v;
{
  register long *src;
  register long i;

  src = (long *)(v->VRAM[r]);
  i = BYTR >> 2; 
  long_clear(src, i);
 }

/* Clear char (r,c).  */
PRIVATE void clrchar(v, r, c)
register struct virterm *v;
{
  register char *p;             /* ptr into video memory */
  register nl;                  /* scan lines per char */
  register bl;                  /* bytes per scan line */

  bl = BYT_LIN;
  p = (char *)(v->VRAM[r] + c);
  nl = FONTH;
  do {
	*p = 0;
	p += bl;
  } while (--nl != 0);
}

/* This function does the copying of the character bitmap from the font to the
   screen.  */
PRIVATE void paint(v, c)
register struct virterm *v;
int c;
{
  register char *vp;            /* ptr into video memory */
  register char *fp;            /* ptr into font */
  register short va;            /* video attribute */
  register long bytlin;		/* bytes per video line */

  if (v->ccol == NCOL) wrap(v);
  vp = (char *)(v->VRAM[v->crow] + v->ccol);
  fp = (char *)fontbase + (c<<3);
  va = v->attr;
  bytlin = BYT_LIN;
  if (va & BOLD)				/* bold */
	  if (va & REVERSE) {			/* reverse-video */
		*vp = (~(*fp) >> 1) & ~(*fp++); vp+=bytlin;
		*vp = (~(*fp) >> 1) & ~(*fp++); vp+=bytlin;
		*vp = (~(*fp) >> 1) & ~(*fp++); vp+=bytlin;
		*vp = (~(*fp) >> 1) & ~(*fp++); vp+=bytlin;
		*vp = (~(*fp) >> 1) & ~(*fp++); vp+=bytlin;
		*vp = (~(*fp) >> 1) & ~(*fp++); vp+=bytlin;
		*vp = (~(*fp) >> 1) & ~(*fp++); vp+=bytlin;
		if (va & UNDERLINE)
			*vp = 0x00;		/* underline on */
		else
			*vp = (~(*fp) >> 1) & ~(*fp);
	  } else {  	               		/* normal */
		*vp = (*fp >> 1) | *fp++; vp+=bytlin;
		*vp = (*fp >> 1) | *fp++; vp+=bytlin;
		*vp = (*fp >> 1) | *fp++; vp+=bytlin;
		*vp = (*fp >> 1) | *fp++; vp+=bytlin;
		*vp = (*fp >> 1) | *fp++; vp+=bytlin;
		*vp = (*fp >> 1) | *fp++; vp+=bytlin;
		*vp = (*fp >> 1) | *fp++; vp+=bytlin;
		if (va & UNDERLINE)
			*vp = 0xff;		/* underline on */
		else
			*vp = (*fp >> 1) | *fp;
	  }
  else
  if (va & REVERSE) {				/* reverse-video */
	*vp = ~(*fp++); vp+=bytlin;
	*vp = ~(*fp++); vp+=bytlin;
	*vp = ~(*fp++); vp+=bytlin;
	*vp = ~(*fp++); vp+=bytlin;
	*vp = ~(*fp++); vp+=bytlin;
	*vp = ~(*fp++); vp+=bytlin;
	*vp = ~(*fp++); vp+=bytlin;
	if (va & UNDERLINE)
			*vp = 0x00;		/* underline on */
		else
			*vp = ~(*fp);
  } else {  	               			/* normal */
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	*vp = *fp++; vp += bytlin;
	if (va & UNDERLINE)
			*vp = 0xff;		/* underline on */
		else
			*vp = *fp;
  }
  (v->ccol)++;
}

/* This function may only be called if the cursor is past the last column. 
   Depending on the current value of v->wrap it wraps to the next line or
   moves back one char. */
PRIVATE void wrap(v)
register struct virterm *v;
{
  if (v->wrap) {
	v->ccol = 0;
	if (v->crow < NROW-1)
		(v->crow)++;
	else
		scroll_up(v);
  } else			/* Don't wrap, clip text at end of line.  */
	(v->ccol)--;
}

/* Special copper list scolling routines.  */
PRIVATE void scroll_up(v)
register struct virterm *v;
{
  u_long x;
  int i;

  x = v->VRAM[0];
  clrline(v, 0);
  for (i=0; i < NROW-1; i++) {
	v->VRAM[i] = v->VRAM[i+1];
  }
  v->VRAM[i] = x;
  if (v->active)
	updatecop(v);
}

PRIVATE void scroll_down(v)
register struct virterm *v;
{
  u_long x;
  int i;

  x = v->VRAM[NROW-1];
  clrline(v, NROW-1);
  for (i=NROW-1; i > 0; i--) {
	v->VRAM[i] = v->VRAM[i-1];
  }
  v->VRAM[i] = x;
  if (v->active)
	updatecop(v);
}

/* Below, the time the console has to be idle before a screen blank occours is
   specified in seconds.  It is set to three minutes.  */
#define BLANKTICKS (180*HZ)

/* Defines for screen blanker states.  */
#define BS_WAITING	0
#define BS_BLANKING	1
#define BS_UNBLANKING	2

/* Countdown to next state change of blanker.  */
PRIVATE int blankcount = BLANKTICKS;

/* Current state of blanker.  */
PRIVATE int blankstate = BS_WAITING;

/* Panic needs this to make sure the screen is immidiately visable before
   switching off the interupts.  */
PUBLIC u_short blanklevel;

/* Unblank the screen slowly if it was blanked.  */
PUBLIC void vdu_ublank()
{
  *DMACON = WSET | BPLEN;
  *BPLCON0 = bplcon0;
  blankstate = BS_UNBLANKING;
  blankcount = 1;
}

/* Set the REAL screen colors to level/16 intensity.  If level is zero, the
   screen is black.  If level is 16 then screen has the colors specified by
   the palette.  */
PRIVATE void vdufade(level)
register u_short level;
{
  register int i;
  register unsigned short j;
  register struct virterm *v = &virterm[cur_cons->tty_line + NR_CONS];
  
  for (i = 0; i < NRCLRS; i++) {
	j = ((((v->color[i] & 0xf00) * level) + 0x800) >> 4) & 0xf00
	  | ((((v->color[i] & 0x0f0) * level) + 0x080) >> 4) & 0x0f0
	  | ((((v->color[i] & 0x00f) * level) + 0x008) >> 4) & 0x00f;
	if (i)
		*color[i] = j;
	else {
		*color[0] = *bar[1] = *bar[3] = j;
		if (barstate) *bar[0] = *bar[2]
		  = ((((~v->color[0] & 0xf00) * level) + 0x800) >> 4) & 0xf00
		  | ((((~v->color[0] & 0x0f0) * level) + 0x080) >> 4) & 0x0f0
		  | ((((~v->color[0] & 0x00f) * level) + 0x008) >> 4) & 0x00f;
		else
			*bar[0] = *bar[2] = j;

	}
  }
}

/* Update cursor sprite position to vduinfo->ccol, vduinfo->crow.  */
PUBLIC void vducursor(v)
register struct virterm *v;
{
  register u_long spr0all;      /* Will be spr0pos and spr0ctl together.  */
  register u_long vstart, vstop, hstart;

  spr0all = 0;
  hstart = ((v->ccol == NCOL ? NCOL-1 : v->ccol) << 2) + 0x7a;
  vstart = ((v->crow) << 3) + 0x28;
  vstop = vstart + SPRITESZ;
  spr0all |= (vstart & 0xff) << 24;
  spr0all |= (hstart & 0x1fe) << 15;
  spr0all |= (vstop & 0xff) << 8;
  if (vstart & 0x100)
	spr0all |= 4;
  if (vstop & 0x100)
	spr0all |= 2;
  spr0all |= hstart & 1;
  *(u_long *)spritemem = spr0all;
  CURSORON;
}

/* Countdown timer for beep.  */
PRIVATE short beepcount;

/* Turn on audio channel 0 to sound an audiable beep.  Turned off by
   vdu_tick.  */
PRIVATE void beepon() {
    *DMACON=WSET|AUD0EN; /* going to beep */
    beepcount=15;         /* 15 / HZ == 0.25 sec */
}

PRIVATE void beepinit()
{
  long *beepdata;

  beepdata = (long *)AllocMem(4L, M_CHIP);
  *beepdata = 0x7f807f80;	/* 127, -128, 127, -128 controls speaker */

  *AUD0VOL = 64;		/* volume to maximum */
  *AUD0PER = 1100;		/* frequency */
  *AUD0LC = (ptr_t)beepdata;	/* point audiochannel to data */
  *AUD0LEN = 2;			/* data length in words */
}

/* This function is called every tick.  It blanks and unblanks the screen,
   blinks the cursor and it turns off beep after a specified numer of
   ticks.  */
PUBLIC void vdu_tick()
{
  register struct virterm *v;

  /* Blank screen if nessecary.  */
  if (blankcount && !--blankcount)
	switch (blankstate) {
		case BS_WAITING:
			blankstate = BS_BLANKING;
		case BS_BLANKING:
			if (blanklevel == 0) {
				*BPLCON0 = NORES;
				*DMACON = WCLR | BPLEN;
			} else {
				vdufade(--blanklevel);
				blankcount = 2;
			}
			break;
		case BS_UNBLANKING:
			v = &virterm[cur_cons->tty_line + NR_CONS];
			if (blanklevel == 16) {
				blankcount = BLANKTICKS;
				blankstate = BS_WAITING;
			} else {
				vdufade(++blanklevel);
				blankcount = 1;
			}
	}
  else
	/* Blink cursor.  */
	if (blinkcount && !--blinkcount) {
		if (blinkstate) {
			CURSOROFF;
		} else {
			CURSORON;
		}
	}

  if (beepcount && !--beepcount)
	*DMACON = WCLR | AUD0EN;	/* If counter now zero: stop sound.  */
}

/* Preform a switch to another virtual console.  The keyboard driver selects a
   new virtual console by handling some special alt-key sequences.  This
   procedure is internally used to make changes to the current console
   visible.  It's the only place where keyboard variables are changed.  */
PUBLIC void vduswitch(tp)
struct tty_struct *tp;
{
  register struct virterm *v;
  register int i;

  virterm[cur_cons->tty_line + NR_CONS].active = FALSE;
  cur_cons = tp;
  v = &virterm[tp->tty_line + NR_CONS];

  if (cur_cons == &tty_struct[0]) {
	BAROFF;
  }

  blankcount = BLANKTICKS;
  blankstate = BS_WAITING;

/* Init the cursor.  */
  if (v->tcem) {
	vducursor(v);
  } else {
	CURSOROFF;
	blinkcount = 0;
  }
/* Keyboard initialization.  */
  keypad = v->vkeypad;
  app_mode = v->vapmode;

/* Set pallette to virterm pallette. */
  vdufade(blanklevel);

  updatecop(v);
/* Tp is now being displayed.  */
  v->active = TRUE;
}

/* Update the list of pointers in the copper list so it matches those of the
   displayed virtual console.  */
PRIVATE void updatecop(v)
register struct virterm	*v;
{
  register int i;

  lock();
  for (i = 0; i < NROW; i++) {
	  *coph[i] = (u_long)(v->VRAM[i]) / 0x10000;
	  *copl[i] = (u_long)(v->VRAM[i]) % 0x10000;
  }
  unlock();
}

/* Initialize a virtual console.  This routine is not only called during
   system startup, thus be careful with memory allocation.  Don't allocate if
   that has already been done.  All other fields may be safely overwritten. 
   Make changes visible if they occur on the current virtual console.  */
PUBLIC void vduinit(tp)
struct tty_struct *tp;
{
  register struct virterm *v = &virterm[tp->tty_line + NR_CONS];
  int i;
  u_long x;

  if (v->vram == 0) {
	v->vram = (u_long)AllocMem(VIDEORAM, M_CHIP);
	v->active = (cur_cons == tp);
  }
  x = v->vram;
  for (i = 0; i < NROW; i++) { v->VRAM[i] = x; x += BYTR; }

  v->color[0] = RGB_WHITE;	/* Background white */
  v->color[1] = RGB_BLACK;	/* Foreground black */
  v->color[17] = RGB_RED;	/* Cursor red */
  v->crow = 0;			/* Move cursor to upper left corner */
  v->ccol = 0;
  v->attr = NORMAL;		/* Clear the attribute byte */
  v->wrap = TRUE;		/* Wrap at end of line */
  v->savcrow = 0;
  v->savccol = 0;
  v->savattr = NORMAL;
  v->savwrap = TRUE;
  v->tcem = TRUE;		/* Text cursor is enabled.  */
  v->vkeypad = FALSE;		/* Default keyboard settings, */
  v->vapmode = FALSE;		/* Not yet implemented in kbd.c.  */
  v->next = 0;
  clrarea(v, 0, 0, NROW-1, NCOL-1);

/* The check used here is a dirty way (due to my lazyness) of checking
   if this is the first terminal ever to be initialized.  */
  if (fontbase == 0) {
	fontbase = (ptr_t)AllocMem((long)NFONTCHARS*FONTHEIGHT, M_ANY);
	for (i = 0; i < NFONTCHARS*FONTHEIGHT; ++i)
		((char *)fontbase)[i] = transdat.fontdata[i];
	fontbase = (ptr_t)((long)fontbase-FONTLOCHAR*FONTHEIGHT);
	 /* there is no data for the first FONTLOCHAR (32) chars */
	spritemem = (u_long *)AllocMem(4*((long)SPRITESZ+1), M_CHIP);
	nospritemem = (u_long *)AllocMem(4*2L, M_CHIP);

	/* COPLISTLEN = 4 * (2 * NROW + NRCLRS + 18) */
	coplistmem = (u_long *)AllocMem(4 * 256L, M_CHIP);
	debuglvl = transdat.debug;
	initvducursor();	/* Create sprite */
	initcopper(v);		/* Create copperlist */
	beepinit();		/* Init the sound stuff */
	bplcon0 = HIRES;	/* Compcolor on, 1 bitplane, HIRES */
	*BPLCON1 = 0;		/* Hor scroll offset to 0 */
	*BPLCON2 = 0x0000;	/* Playfields in front of sprites */
	*BPL1MOD = 0;		/* Odd bitplane mod to 0 (no interlace) */
	*DDFSTRT = DDFSTRTH;	/* Set them magic values for HIRES */
	*DDFSTOP = DDFSTOPH;
	*DIWSTRT = DIWSTRTH;
	*DIWSTOP = DIWSTOPH;
	*DMACON = WSET | BPLEN;	/* Enable bitplane dma */
	*DMACON = WSET | COPEN;	/* Enable copper dma */
	*DMACON = WSET | SPREN;	/* Enable sprite dma */
	if (v->active) {
		/* The screen is black at boot time.  So the blanklevel
		   should be zero for the screen to fade in.  */
		blanklevel = 0;
	}
  }
  if (v->active)
	vduswitch(tp);		/* (re)initialize copper list etc. */
	vdu_ublank();		/* unblank screen */
}


/* Create the cursor sprite and an empty sprite.  */
PRIVATE void initvducursor()
{
  u_long *src, *dest;
  int i;
  static long defcursor[SPRITESZ+1]={
	0x9188a100,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x03c00000,
	0x03c00000,
	0x03c00000,
	0x03c00000,
	0x03c00000,
	0x03c00000,
	0x03c00000,
	0x03c00000,
	0x00000000,
	0x00000000,
	0x00000000,
	0x00000000
  };

  src = (u_long *)defcursor;
  dest = spritemem;
  for (i = 0; i <= SPRITESZ; ++i)
	*dest++ = *src++;
  nospritemem[0] = nospritemem[1] = 0;
}


/* Put the copperlist at coplistmem (doesn't that sound simple!).  For those
   who don't have the faintest idea what a copperlist is I will explain.  The
   copperlist is a program for the copper.  The copper is a coprocessor that
   runs alongside the CPU, fetching its own instructions from the copperlist,
   by using dma.  It performs tasks that have to be done screen-synchronized
   every time the beam reaches a certain spot on the crt, when a vblank occurs
   it automagically jumps to the start of the copperlist.  */
PRIVATE void initcopper(v)
struct virterm *v;
{
    u_short *p,copcom;
    int i;

    p = (u_short *)coplistmem;
    copcom = 0x0180;		/* Move 0x0180, color.  */
    for (i = 0; i < NRCLRS; i++, copcom += 0x0002) {
	*(p++) = copcom;
	color[i] = p;
	*(p++) = RGB_BLACK;
    }
    *(p++) = 0x0120; sprh = p; *(p++) = (u_long)nospritemem/0x10000;
    *(p++) = 0x0122; sprl = p; *(p++) = (u_long)nospritemem%0x10000;
    *(p++) = 0x0124; *(p++) = (u_long)nospritemem/0x10000;
    *(p++) = 0x0126; *(p++) = (u_long)nospritemem%0x10000;
    *(p++) = 0x0128; *(p++) = (u_long)nospritemem/0x10000;
    *(p++) = 0x012a; *(p++) = (u_long)nospritemem%0x10000;
    *(p++) = 0x012c; *(p++) = (u_long)nospritemem/0x10000;
    *(p++) = 0x012e; *(p++) = (u_long)nospritemem%0x10000;
    *(p++) = 0x0130; *(p++) = (u_long)nospritemem/0x10000;
    *(p++) = 0x0132; *(p++) = (u_long)nospritemem%0x10000;
    *(p++) = 0x0134; *(p++) = (u_long)nospritemem/0x10000;
    *(p++) = 0x0136; *(p++) = (u_long)nospritemem%0x10000;
    *(p++) = 0x0138; *(p++) = (u_long)nospritemem/0x10000;
    *(p++) = 0x013a; *(p++) = (u_long)nospritemem%0x10000;
    *(p++) = 0x013c; *(p++) = (u_long)nospritemem/0x10000;
    *(p++) = 0x013e; *(p++) = (u_long)nospritemem%0x10000;

/* The code below sets up a copperlist in which the bitmap pointer is
   reinitzialized every eight scanlines, which is one row.  The actual values
   of the pointers are put in the copperlist by updatecop.  */

/* Draw a bar just above the text window.  */
    copcom = 0x280f;
    *(p++) = copcom; *(p++) = 0xfffe;
    *(p++) = 0x180;
    bar[0] = p;
    *(p++) = RGB_BLACK;
    copcom += 0x0400;
    *(p++) = copcom; *(p++) = 0xfffe;
    *(p++) = 0x180;
    bar[1] = p;
    *(p++) = RGB_WHITE;

    copcom = 0x2c0f;				/* Wait pos x=0x0f y=0x2c.  */
    for (i = 0; i < NROW; i++) {
	if (copcom < 0x0800) {			/* This is a kludge to  */
	    *(p++) = 0xffdf;			/* get the copper to wait */
	    *(p++) = 0xfffe;			/* for lines > $ff.  */
	}
	*(p++) = copcom; *(p++) = 0xfffe;	/* Wait for line.  */
	*(p++) = 0x00e0;			/* These set the screen  */
	coph[i] = p;				/* pointer.  */
	p++;
	*(p++) = 0x00e2;
	copl[i] = p;
	p++;
	copcom = (copcom + 0x0800) % 0x10000;	/* Position of next line.  */
    }

/* Draw a bar just below the text window.  */
    *(p++) = copcom; *(p++) = 0xfffe;
    *(p++) = 0x180;
    bar[2] = p;
    *(p++) = RGB_BLACK;
    copcom += 0x0400;
    *(p++) = copcom; *(p++) = 0xfffe;
    *(p++) = 0x180;
    bar[3] = p;
    *(p++) = RGB_WHITE;

    *(p++) = 0xffff; *(p++) = 0xfffe;		/* Wait till next vblank.  */

    *COP1LC = (ptr_t)coplistmem;    /* Switch copper to new copperlist. */
    *COPJMP1 = 0;		    /* Force (strobe) copper to COP1LC.  */
}

#endif /* (MACHINE == AMIGA) */
