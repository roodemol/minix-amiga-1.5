/* Amiga rs232.c derived from PC/ST version by Andy Tanenbaum and kub.
   Amiga support by Michael Brouwer.  */

#include "kernel.h"
#include <sgtty.h>
#include "tty.h"
#include "amhardware.h"

#if (NR_RS_LINES > 1)
#error				/* Only one physical RS232 line available */
#endif

/* Switches.
 * #define C_RS232_INT_HANDLERS to use the interrupt handlers in this file.
 * #define NO_HANDSHAKE to avoid requiring CTS for output.
 */

#define UART_FREQ		3563220L	/* timer frequency */

/* Interrupt status bits. */
#define IS_TBE			(1 << 13)

/* Line control bits. */
#define LC_NO_PARITY		0
#define LC_ODD_PARITY		1
#define LC_EVEN_PARITY		2
#define LC_DATA_BITS		3

/* Line status bits. */
#define LS_OVERRUN_ERR		OVRUN

/* Modem control bits. */
#define MC_RTS			(1 << 6)
#define MC_DTR			(1 << 7)

/* Modem status bits. */
#define MS_CD			(1 << 5)
#define MS_CTS			(1 << 4)
#define MS_DSR			(1 << 3)

#define CTABSZ 256
PRIVATE u_short ctab[CTABSZ];
PRIVATE u_short rec_mask; /* receive mask to mask out stopbits */
PRIVATE u_short dat_mask; /* receive mask to get databits only */

#define DEF_BAUD             1200	/* default baud rate */
#define DATA_BITS_SHIFT         8	/* amount data bits shifted in mode */

/* Input buffer watermarks.
 * The external device is asked to stop sending when the buffer
 * exactly reaches high water, or when TTY requests it.
 * TTY is also notified directly (rather than at a later clock tick) when
 * this watermark is reached.
 * A lower threshold could be used, but the buffer size and wakeup intervals
 * are chosen so the watermark shouldn't be hit at reasonable baud rates,
 * so this is unnecessary - the throttle is applied when TTY's buffers
 * get too full.
 * The low watermark is invisibly 0 since the buffer is always emptied all
 * at once.
 */
#define RS_IHIGHWATER (3 * RS_IBUFSIZE / 4)

/* Macros to handle flow control.
 * Time is critical - already the function call for lock()/restore() is
 * annoying.
 * istart() tells external device we are ready by raising RTS.
 * istop() tells external device we are not ready by dropping RTS.
 * DTR is kept high all the time (it probably should be raised by open and
 * dropped by close of the device).  NOTE: The modem lines are active low.
 */
#define set_porta(msk,val) { register int s = lock();		\
			       *PRAB = *PRAB & (msk) | (val);	\
			     restore(s);	}
#define istart(rs)         { set_porta( ~(MC_DTR | MC_RTS),0 ); \
			     (rs)->idevready = TRUE;	}
#define istop(rs)          { set_porta( ~MC_DTR, MC_RTS );	\
			     (rs)->idevready = FALSE;	}

/* Transmitter ready test.  */
#define txready(rs)          (*SERDATR & IS_TBE)

/* Read a byte from rs232.  */
#define SIAIN                (*SERDATR & dat_mask)

/* Write a byte to rs232.  */
#define SIAOUT(x)            *SERDAT = ctab[(x)]

/* CTS not yet implemented.  */
#define devready(rs)         MS_CTS

/* Types. */
typedef unsigned char bool_t;	/* boolean */

/* RS232 device structure, one per device.  */
struct rs232_s {
  int minor;			/* minor number of this line (base 0) */

  bool_t idevready;		/* nonzero if we are ready to receive (RTS) */
  bool_t ittyready;		/* nonzero if TTY is ready to receive */
  char *ibuf;			/* start of input buffer */
  char *ibufend;		/* end of input buffer */
  char *ihighwater;		/* threshold in input buffer */
  char *iptr;			/* next free spot in input buffer */

  unsigned char ostate;		/* combination of flags: */
#define ODEVREADY MS_CTS	/* external device hardware ready (CTS) */
#define ODONE          1	/* output completed (< output enable bits) */
#define OQUEUED     0x20	/* output buffer not empty */
#define ORAW           2	/* raw mode for xoff disable (< enab. bits) */
#define OSWREADY    0x40	/* external device software ready (no xoff) */
#define OWAKEUP        4	/* tty_wakeup() pending (asm code only) */
#if (ODEVREADY | 0x63) == 0x63
#error				/* bits are not unique */
#endif
  unsigned char oxoff;		/* char to stop output */
  char *obufend;		/* end of output buffer */
  char *optr;			/* next char to output */

  unsigned char lstatus;	/* last line status */
  unsigned char pad;		/* ensure alignment for 16-bit ints */
  unsigned framing_errors;	/* error counts (no reporting yet) */
  unsigned overrun_errors;
  unsigned parity_errors;
  unsigned break_interrupts;

  char ibuf1[RS_IBUFSIZE + 1];	/* 1st input buffer, guard at end */
  char ibuf2[RS_IBUFSIZE + 1];	/* 2nd input buffer (for swapping) */
};

/* Table and macro to translate an RS232 minor device number to its
 * struct rs232_s pointer.
 */
struct rs232_s *p_rs_addr[NR_RS_LINES];

#define rs_addr(minor) (p_rs_addr[minor])

PUBLIC struct rs232_s rs_lines[NR_RS_LINES];

#if C_RS232_INT_HANDLERS
FORWARD _PROTOTYPE( void in_int, (struct rs232_s *rs)			);
#endif

FORWARD _PROTOTYPE( void out_int, (struct rs232_s *rs)			);
FORWARD _PROTOTYPE( int rs_config, (int minor, int in_baud, int out_baud, \
		   int parity, int stop_bits, int data_bits, int mode)	);
FORWARD _PROTOTYPE( void init_ctab, (int stopbits, int databits, \
				     int par, int divisor)		);
  

/* High level routines (should only be called by TTY). */

/*==========================================================================*
 *				rs_config			 	    *
 *==========================================================================*/
PRIVATE int rs_config(minor, in_baud, out_baud, parity, stop_bits, data_bits,
		      mode)
int minor;			/* which rs line */
int in_baud;			/* input speed: 110, 300, 1200, etc */
int out_baud;			/* output speed: 110, 300, 1200, etc */
int parity;			/* LC_something */
int stop_bits;			/* 2 (110 baud) or 1 (other speeds) */
int data_bits;			/* 5, 6, 7, or 8 */
int mode;			/* sgtty.h sg_mode word */
{
/* Set various line control parameters for RS232 I/O.
 * If DataBits == 5 and StopBits == 2, 8250 will generate 1.5 stop bits.
 * The 8250 can't handle split speed, but we have propagated both speeds
 * anyway for the benefit of future UART chips.
 */

  int divisor;
  int line_controls;
  register struct rs232_s *rs;

  rs = rs_addr(minor);

  /* Precalculate divisor and line_controls for reduced latency. */
  if (in_baud < 50) in_baud = DEF_BAUD;	/* prevent divide overflow */
  if (out_baud < 50) out_baud = DEF_BAUD;	/* prevent divide overflow */
  if (in_baud != out_baud) {
    printf("input baudrate and output baudrate should be equal,\n");
    if (in_baud>out_baud)
        out_baud=in_baud;
    else
        in_baud=out_baud;
    printf("setting both to %d baud.\n", in_baud);
  }
  divisor = (int) (UART_FREQ / in_baud);	/* CIA can't hack 2 speeds */
  init_ctab(stop_bits, data_bits, parity, divisor);
  if (mode & RAW)
	rs->ostate |= ORAW;
  else
	rs->ostate &= ~ORAW;
  unlock();
  return( (out_baud / 100) << 8) | (in_baud / 100);
}


/*==========================================================================*
 *				init_ctab			 	    *
 *==========================================================================*/
PRIVATE void init_ctab(stop_bits, data_bits, parity, divisor)
int stop_bits;
int data_bits;
int parity;
int divisor;
{
    int i, firststop, pbit, bitpos, j;

    for (i = 0; i<CTABSZ; ++i) {
        ctab[i] = i & ((1<<data_bits)-1);
        if (parity == LC_NO_PARITY)
            firststop = data_bits;
        else {
            /* compute the parity bit */
            firststop = data_bits+1; /* keep space for parity bit */
            for (pbit = 0, bitpos = 0; bitpos < data_bits; ++bitpos)
                if (i & (1<<bitpos))
                    pbit ^= 1;
            if (parity == LC_ODD_PARITY)
                pbit ^= 1;
            if (pbit)
                /* set the parity bit */
                ctab[i] |= 1<<data_bits;
        }
        /* set the stopbits */
        for (j = stop_bits, bitpos = firststop; j > 0; --j, ++bitpos)
            ctab[i] |= 1<<bitpos;
    }
    dat_mask=(1<<data_bits)-1;
    rec_mask=(1<<(data_bits + stop_bits + (parity == LC_NO_PARITY ? 0 : 1)))-1;
    *SERPER= (0x7fff & (u_short)(divisor -1)) | (firststop <= 8 ? 0 : 0x8000);
}


/*==========================================================================*
 *				rs_ioctl			 	    *
 *==========================================================================*/
PUBLIC int rs_ioctl(minor, mode, speeds)
int minor;			/* which rs line */
int mode;			/* sgtty.h sg_mode word */
int speeds;			/* low byte is input speed, next is output */
{
/* Set the UART parameters. */

  int data_bits;
  int in_baud;
  int out_baud;
  int parity;
  int stop_bits;

  in_baud = 100 * (speeds & BYTE);
  if (in_baud == 100) in_baud = 110;
  out_baud = 100 * ((speeds >> 8) & BYTE);
  if (out_baud == 100) out_baud = 110;
  parity = LC_NO_PARITY;
  if (mode & ODDP) parity = LC_ODD_PARITY;
  if (mode & EVENP) parity = LC_EVEN_PARITY;
  stop_bits = in_baud == 110 ? 2 : 1;	/* not quite cricket */
  data_bits = 5 + ((mode >> DATA_BITS_SHIFT) & LC_DATA_BITS);
  return(rs_config(minor, in_baud, out_baud, parity, stop_bits, data_bits,
		     mode));
}


/*==========================================================================*
 *				rs_inhibit				    *
 *==========================================================================*/
PUBLIC void rs_inhibit(minor, inhibit)
int minor;			/* which rs line */
bool_t inhibit;			/* nonzero to inhibit, zero to uninhibit */
{
/* Update inhibition state to keep in sync with TTY. */

  register struct rs232_s *rs;

  rs = rs_addr(minor);
  lock();
  if (inhibit)
	rs->ostate &= ~OSWREADY;
  else
	rs->ostate |= OSWREADY;
  unlock();
}


/*==========================================================================*
 *				rs_init					    *
 *==========================================================================*/
PUBLIC int rs_init(minor)
int minor;			/* which rs line */
{
/* Initialize RS232 for one line. */

  register struct rs232_s *rs;
  int speed;
#if (CHIP == INTEL)
  port_t this_8250;
#endif

  rs = rs_addr(minor) = &rs_lines[minor];

  /* Record minor number. */
  rs->minor = minor;

  /* Set up input queue. */
  rs->iptr = rs->ibuf = rs->ibuf1;
  rs->ibufend = rs->ibuf1 + RS_IBUFSIZE;
  rs->ihighwater = rs->ibuf1 + RS_IHIGHWATER;
  rs->ittyready = TRUE;		/* idevready set to TRUE by istart() */

  /* Set up the hardware to a base state, in particular
   *	o turn off DTR (MC_DTR) to try to stop the external device.
   *	o disable interrupts at the chip level, to force an edge transition
   *	  on the 8259 line when interrupts are next enabled and active.
   *	  RS232 interrupts are guaranteed to be disabled now by the 8259
   *	  mask, but there used to be trouble if the mask was set without
   *	  handling a previous interrupt.
   *	o be careful about the divisor latch.  It may be enabled now, and
   *	  that used to cause trouble when interrupts were enabled too early
   *	  (see comment in rs_config()).  Call rs_config() early to avoid this.
   */
  istop(rs);			/* sets modem_ctl_port */
  speed = rs_config(minor, DEF_BAUD, DEF_BAUD, LC_NO_PARITY, 1, 8, RAW);

  /* Clear any harmful leftover interrupts.  An output interrupt is harmless
   * and will occur when interrupts are enabled anyway.  Set up the output
   * queue using the status from clearing the modem status interrupt.
   */
  rs->ostate = devready(rs) | ORAW | OSWREADY;	/* reads modem_ctl_port */
  enable_int(RBF|TBE);		/* enable receive buffer full and transmit
				 * buffer empty interrupts.  */
  istart(rs);			/* Tell external device we are ready. */
  return(speed);
}


/*==========================================================================*
 *				rs_istop				    *
 *==========================================================================*/
PUBLIC void rs_istop(minor)
int minor;			/* which rs line */
{
/* TTY wants RS232 to stop input.
 * RS232 drops RTS but keeps accepting input until its buffer overflows.
 */

  register struct rs232_s *rs;

  rs = rs_addr(minor);
  lock();
  rs->ittyready = FALSE;
  istop(rs);
  unlock();
}


/*==========================================================================*
 *				rs_istart				    *
 *==========================================================================*/
PUBLIC void rs_istart(minor)
int minor;			/* which rs line */
{
/* TTY is ready for another buffer full of input from RS232.
 * RS232 raises RTS unless its own buffer is already too full.
 */

  register struct rs232_s *rs;

  rs = rs_addr(minor);
  lock();
  rs->ittyready = TRUE;
  if (rs->iptr < rs->ihighwater) istart(rs);
  unlock();
}


/*==========================================================================*
 *				rs_ocancel				    *
 *==========================================================================*/
PUBLIC void rs_ocancel(minor)
int minor;			/* which rs line */
{
/* Cancel pending output. */

  register struct rs232_s *rs;

  rs = rs_addr(minor);
  lock();
  if (rs->ostate & ODONE) tty_events -= EVENT_THRESHOLD;
  rs->ostate &= ~(ODONE | OQUEUED);
  unlock();
}


/*==========================================================================*
 *				rs_read					    *
 *==========================================================================*/
PUBLIC int rs_read(minor, bufindirect, odoneindirect)
int minor;			/* which rs line */
char **bufindirect;		/* where to return pointer to our buffer */
bool_t *odoneindirect;		/* where to return output-done status */
{
/* Swap the input buffers, giving the old one to TTY, and restart input. */

  register char *ibuf;
  int nread;
  register struct rs232_s *rs;

  rs = rs_addr(minor);
  *odoneindirect = rs->ostate & ODONE;
  if (rs->iptr == (ibuf = rs->ibuf)) return(0);
  *bufindirect = ibuf;
  lock();
  nread = rs->iptr - ibuf;
  tty_events -= nread;
  if (ibuf == rs->ibuf1)
	ibuf = rs->ibuf2;
  else
	ibuf = rs->ibuf1;
  rs->ibufend = ibuf + RS_IBUFSIZE;
  rs->ihighwater = ibuf + RS_IHIGHWATER;
  rs->iptr = ibuf;
  if (!rs->idevready && rs->ittyready) istart(rs);
  unlock();
  rs->ibuf = ibuf;
  return(nread);
}


/*==========================================================================*
 *				rs_setc					    *
 *==========================================================================*/
PUBLIC void rs_setc(minor, xoff)
int minor;			/* which rs line */
int xoff;			/* xoff character */
{
/* RS232 needs to know the xoff character. */

  rs_addr(minor)->oxoff = xoff;
}


/*==========================================================================*
 *				rs_write				    *
 *==========================================================================*/
PUBLIC void rs_write(minor, buf, nbytes)
int minor;			/* which rs line */
char *buf;			/* pointer to buffer to write */
int nbytes;			/* number of bytes to write */
{
/* Tell RS232 about the buffer to be written and start output.
 * Previous output must have completed.
 */

  register struct rs232_s *rs;

  rs = rs_addr(minor);
  lock();
  rs->obufend = (rs->optr = buf) + nbytes;
  rs->ostate |= OQUEUED;
  if (txready(rs)) out_int(rs);
  unlock();
}


/* Low level (interrupt) routines. */

#if C_RS232_INT_HANDLERS
/*==========================================================================*
 *				rbf_int					    *
 *==========================================================================*/
PUBLIC void rbf_int() {
  register struct rs232_s *rs;

  rs = rs_addr(0);
  in_int(rs);
  *INTREQ = WCLR | RBF;
}

/*==========================================================================*
 *				in_int					    *
 *==========================================================================*/
PRIVATE void in_int(rs)
register struct rs232_s *rs;	/* line with input interrupt */
{
/* Read the data which just arrived.
 * If it is the oxoff char, clear OSWREADY, else if OSWREADY was clear, set
 * it and restart output (any char does this, not just xon).
 * Put data in the buffer if room, otherwise discard it.
 * Set a flag for the clock interrupt handler to eventually notify TTY.
 */

  if (rs->ostate & ORAW)
	*rs->iptr = SIAIN;
  else if ( (*rs->iptr = SIAIN) == rs->oxoff)
	rs->ostate &= ~OSWREADY;
  else if (!(rs->ostate & OSWREADY)) {
	rs->ostate |= OSWREADY;
	if (txready(rs)) out_int(rs);
  }
  if (rs->iptr < rs->ibufend) {
	++tty_events;
	if (++rs->iptr == rs->ihighwater) istop(rs);
  }
}


/*==========================================================================*
 *				rs_write_int				    *
 *==========================================================================*/
PUBLIC void rs_write_int()
{
  register struct rs232_s *rs;

  rs = rs_addr(0);
  out_int(rs);
}
#endif /* C_RS232_INT_HANDLERS (except out_int is used from high level) */


/*==========================================================================*
 *				out_int					    *
 *==========================================================================*/
PRIVATE void out_int(rs)
register struct rs232_s *rs;	/* line with output interrupt */
{
/* If there is output to do and everything is ready, do it (local device is
 * known ready).
 * Interrupt TTY to indicate completion.
 */

  int s;
  if (rs->ostate >= (ODEVREADY | OQUEUED | OSWREADY)) {
	/* Bit test allows ORAW and requires the others. */
	SIAOUT(*rs->optr);
	if (++rs->optr >= rs->obufend) {
		tty_events += EVENT_THRESHOLD;
		rs->ostate ^= (ODONE | OQUEUED);  /* ODONE on, OQUEUED off */
		s = lock();
		tty_wakeup();	/* Safe, for complicated resons.  */
		restore(s);
	}
  }
}
