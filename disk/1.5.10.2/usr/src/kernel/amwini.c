#if (MACHINE == AMIGA)

/* "amwini.c"					Author: Raymond Michiels
 *
 * This file contains a driver which supports the following hard disks:
 *
 *	Commodore A590 XT / SCSI
 *	Commodore A2090 SCSI (not ST-506!)
 *	Commodore A2091 SCSI
 *	Commodore A3000 SCSI
 *
 * The driver supports two operations: read a block and write a block.
 * It accepts two messages, one for reading and one for writing,
 * both using message format m2 and with the same parameters:
 *
 *    m_type      DEVICE    PROC_NR     COUNT    POSITION  ADRRESS
 * ----------------------------------------------------------------
 * |  DISK_READ | device  | proc nr |  bytes  |  offset | buf ptr |
 * |------------+---------+---------+---------+---------+---------|
 * | DISK_WRITE | device  | proc nr |  bytes  |  offset | buf ptr |
 * |--------------------------------------------------------------|
 * |SCATTERED_IO| device  | proc nr | requests|         | iov ptr |
 * ----------------------------------------------------------------
 *
 * The file contains one entry point:
 *
 *	winchester_task: main entry when system is brought up
 *
 *
 * Minor device numbers are coded as follows:
 *
 *	 (MSB)					   (LSB)
 *	+-----+-----+-----+-----+-----+-----+-----+-----+
 *	|     address     |    LUN    |    partition    |
 *	+-----+-----+-----+-----+-----+-----+-----+-----+
 *
 *	     0-6 = SCSI     SCSI LUN   AmigaDOS partition
 *	      7  = XT        XT0/XT1	(0 = whole drive)
 *
 */

#include "kernel.h"
#include <minix/callnr.h>
#include <minix/com.h>
#include "proc.h"
#include "amhardware.h"
#include "amwini.h"

#define SECTOR_SIZE	512		/* physical sector size in bytes */
#define MaxTransfer	(18 * 1024)
#define MaxLun		1		/* luns > 1 somehow cause problems */

#define ID_RDSK		0x5244534b
#define ID_PART		0x50415254

typedef unsigned long ULONG;
typedef unsigned short UWORD;

struct part {
	char *p_name;
	ULONG p_start;			/* first byte (mult of SECTOR_SIZE) */
	ULONG p_size;			/* size in bytes */
};

struct XTinfo {
	UWORD XT_nr_cyl;		/* number of tracks (not used) */
	UWORD XT_nr_sec;		/* number of sectors per track */
	UWORD XT_nr_hd;			/* number of heads */
	UWORD XT_nr_spcyl;		/* number of sec/cyl (nr_sec * nr_hd) */
};

struct XTcommand {
	u_char XT_command;		/* One of the HD commands. */
	u_char XT_head;			/* Head number. */
	u_char XT_sector;		/* Sector number + 2 MSBits of cyl */
	u_char XT_cylinder;		/* Track number (LSByte only) */
	u_char XT_nblocks;		/* Number of blocks for read/write */
	u_char XT_res;			/* Unknown. Value: 0 */
};

PRIVATE struct part part[256];		/* one for each minor dev number */

PRIVATE struct XTinfo XTinfo[] = {	/* only 2 (act.1) XT drives supported */
	{2, 17, 2, 1},			/* default values */
	{2, 17, 2, 1}
};

PRIVATE struct XTcommand sense_cmd = { XT_CMD_SENSE, 0, 0, 0, 0, 0 };

PRIVATE u_char *board;
PRIVATE long block[SECTOR_SIZE / sizeof(long)];
PRIVATE message mess, dummy_mess;	/* message buffer for in and out */
PRIVATE u_char SCSIstat;
PRIVATE int XTlock;
PRIVATE int a590 = 0, a2091 = 0,a2090 = 0, a3000 = 0;
PRIVATE char *xfer_buf;

/* remember forward declarations... */

FORWARD int HDrdwr1XT(), HDrdwr1SCSI(), HDrdwr2XT(), HDrdwr2SCSI();
FORWARD char *BtoCstr();


/*===========================================================================*
 *                              winchester_task                              *
 *===========================================================================*/


PUBLIC void winchester_task()
{
  register int r, caller, procno;

  if (transdat.hdc != (void *)-1L) /* harddisk controller address override */
	board = (u_char *)transdat.hdc;
  else {
	board = (u_char *)0;
	for (r=0; r<transdat.nconfdevs; ++r) {
		int type, product;

		if (transdat.mconfdevs[r].rom_manufacturer != 0x0202)
			continue;
		type = transdat.mconfdevs[r].rom_type;
		product = transdat.mconfdevs[r].rom_product;

		if ((type == 0xd1) && (product == 0x02)) {
			a590 = 1;
			break;
		}
		if ((type == 0xd1) && (product == 0x03)) {
			a2091 = 1;
			break;
		}
		if ((type == 0xc1) && (product == 0x01)) {
			a2090 = 1;
			break;
		}
	}
	if (a590 || a2090 || a2091)
		board = (u_char *)transdat.mconfdevs[r].boardaddr;

	if (!board && transdat.scsidevpresent) { /* motherboard scsi contr. */
		board = A3000_HD_BOARD;
		a3000 = 1;
	}
  }

  if (board) {
	int addr, lun;

	if (a3000)
		xfer_buf = (char *)AllocMem((long)MaxTransfer, M_FAST32);

	setup_vars();
	enable_int(PORTS);

	SCSI_reset();

	for (addr = 0; addr < 8; addr++)
		for (lun = 0; lun < MaxLun; lun++)
			init_dev(addr, lun);
  }

  /*
   * The main loop of the disk task.
   * It waits for a message, carries it out, and sends a reply.
   */
  while (TRUE) {
	receive(ANY, &mess);
	if (mess.m_source < 0) {
		/* panic("disk task got message from ", mess.m_source); */
		printf("disk task got message from %d\n", mess.m_source);
	}
	caller = mess.m_source;
	procno = mess.PROC_NR;

	/* Now carry out the work. */
	switch (mess.m_type) {
	  case DISK_READ:
	  case DISK_WRITE:	r = do_rdwt(&mess);	break;
	  case SCATTERED_IO:	r = do_vrdwt(&mess, do_rdwt); break;
	  default:		r = EINVAL;		break;
	}

	/* Finally, prepare and send the reply message. */
	mess.m_type = TASK_REPLY;
	mess.REP_PROC_NR = procno;
	mess.REP_STATUS = r;	/* # of bytes transferred or error code */
	send(caller, &mess);	/* send reply to caller */
  }
}


/*===========================================================================*
 *				do_rdwt					     *
 *===========================================================================*/
PRIVATE int do_rdwt(mp)
register message *mp;
{
  struct proc *rp;
  int r, rw, minor;
  unsigned int count;
  long offset;
  phys_bytes address;

  if (!board) {				/* No HD connected */
	static int err_shown = 0;

	if (!err_shown) {
		err_shown = 1;
		printf("Couldn't find harddisk controller!\n");
	}
	return(EIO);
  }
  rw = mp->m_type;
  minor = mp->DEVICE;
  if (minor < 0 || minor > 255)
	return(EIO);
  if (part[minor].p_size == 0)		/* Illegal partition. */
	return(EIO);

  offset = mp->POSITION;		/* Offset and count must be a */
  if ((offset % SECTOR_SIZE) != 0)	/* multiple of SECTOR_SIZE. */
	return(EINVAL);

  count = mp->COUNT;
  if ((count % SECTOR_SIZE) != 0)
	return(EINVAL);

  if (count > MaxTransfer)
	return(EINVAL);

  if (count == 0)
	return(0);

  if (offset + count > part[minor].p_size) {
	if (offset >= part[minor].p_size)
		return(0);
	count = part[minor].p_size - offset;
  }

  rp = proc_addr(mp->PROC_NR);

  address = umap(rp, D, (vir_bytes) mp->ADDRESS, (vir_bytes) count);
  if (address == 0)
	return(EINVAL);

  rp->p_physio = 1;			/* Disable (un)shadowing. */

  r = HDrdwr(minor, address, count, offset, mp->m_type);

  rp->p_physio = 0;			/* Enable (un)shadowing. */
  if (r != OK)
	return(EIO);
  return(count);			/* Return number of bytes xferred. */
}


PRIVATE int XT_send_cmd(cmd)		/* send XT command */
struct XTcommand *cmd;
{
  register u_char *xt_status = board + XT_STATUS;
  register u_char *xt_data = board + XT_DATA;
  register u_char *p = (u_char*)cmd;
  register int i, loop = 0;

  board[XT_SELECT] = 0;
  if (cmd->XT_command == XT_CMD_READ || cmd->XT_command == XT_CMD_WRITE)
	XTlock = lock();

  while (!(*xt_status & XT_ST_REQ)) {
	if (loop++ > 1000) {
		printf("wini: XT_send_cmd failed", NO_NUM);
		return(-1);
	}
  }
  for (i = 0; i < 6; i++) {
	while (!(*xt_status & XT_ST_REQ))
		;
	*xt_data = *p++;
  }
  return(0);
}


/*===========================================================================*
 *				HDrdwr1/2XT				     *
 *===========================================================================*/

PRIVATE int HDrdwr1XT(addr, lun, HDblk, nblks, command)
int addr, lun;				/* ignored */
unsigned long HDblk;
unsigned int nblks;
int command;				/* DISK_{READ|WRITE} */
{
  struct XTcommand cmd;
  int hd, st, cyl;

  if (!XT_connected(lun)) { XTlock = lock(); return(-1); }

  cyl = HDblk / XTinfo[lun].XT_nr_spcyl;
  hd = HDblk / XTinfo[lun].XT_nr_sec % XTinfo[lun].XT_nr_hd;
  st = HDblk % XTinfo[lun].XT_nr_sec;

  cmd.XT_command = (command == DISK_WRITE) ? XT_CMD_WRITE : XT_CMD_READ;
  cmd.XT_head = hd;
  cmd.XT_sector = ((cyl >> 8) << 6 | st);
  cmd.XT_cylinder = cyl;
  cmd.XT_nblocks = nblks;
  cmd.XT_res = 0;
  return(XT_send_cmd(&cmd));
}

PRIVATE int HDrdwr2XT()			/* Trailing common code for rd/wr */
{
  int i;
  u_char stat;

  while ((board[XT_STATUS] & XT_ST_REQ) == 0)
	;
  if ((stat = board[XT_DATA]) != 0) {	/* error */
	printf("sending XT_CMD_SENSE on %02x\n", stat);
	XT_send_cmd(&sense_cmd);
	while (!(board[XT_STATUS] & XT_ST_REQ))
		;
	stat = board[XT_DATA];
	for (i = 0; i < 3; i++) {
		while (!(board[XT_STATUS] & XT_ST_REQ))
			;
		if (board[XT_DATA]);
	}
	if (stat) printf("after sense: error %d\n", stat);
	board[XT_STATUS] = 0;
	*CNTR = 0;
	return(stat);
  }
  return(0);
}

/*===========================================================================*
 *				HDrdwr1/2SCSI				     *
 *===========================================================================*/

PRIVATE int HDrdwr1SCSI(addr, lun, HDblk, nblks, command)
int addr, lun;
unsigned long HDblk;
unsigned int nblks;
int command;				/* DISK_{READ|WRITE} */
{
  register u_char *SCSI_addr = SASR;
  register u_char *SCSI_val = SCMD;
  unsigned int nbytes = nblks * SECTOR_SIZE;
  char dummy;

#define poke(addr, val) {*SCSI_addr = addr; *SCSI_val = (val); }
#define peek(addr) (*SCSI_addr = addr, *SCSI_val)

  dummy = peek(WD_SCSI_STAT);

  poke(WD_CONTROL, WD_CNTL_DMA);	/* select data xfer mode DMA */

  poke(WD_SYNC_XFER, 64);

  poke(WD_TARGET_LUN, lun);

  poke(WD_DEST_ID, addr);

  if ((HDblk < 1048576 - 256) && (nblks <= 256)) {
	poke(WD_CDB+0, command == DISK_WRITE ? WD_CDB_WRITE : WD_CDB_READ);
	poke(WD_CDB+1, (lun << 5) | (HDblk >> 16));
	poke(WD_CDB+2, HDblk >> 8);
	poke(WD_CDB+3, HDblk);
	poke(WD_CDB+4, nblks);		/* # blks (0 means 256) */
	poke(WD_CDB+5, 0);
  } else {
	poke(WD_CDB+0, command == DISK_WRITE ? WD_CDB_EX_WR : WD_CDB_EX_RD);
	poke(WD_CDB+1, lun << 5);
	poke(WD_CDB+2, HDblk >> 24);
	poke(WD_CDB+3, HDblk >> 16);
	poke(WD_CDB+4, HDblk >> 8);
	poke(WD_CDB+5, HDblk);
	poke(WD_CDB+6, 0);
	poke(WD_CDB+7, nblks >> 8);
	poke(WD_CDB+8, nblks);
	poke(WD_CDB+9, 0);
  }

  poke(WD_XCNT_H, nbytes >> 16);
  poke(WD_XCNT_M, nbytes >> 8);	/* # bytes to be tranfered */
  poke(WD_XCNT_L, nbytes);

  dummy = peek(WD_SCSI_STAT);

  poke(WD_CMD, WD_CMD_SELXFER);	/* SELECT-AND-TRANSFER */

  return(0);
}


PRIVATE int HDrdwr2SCSI()
{
  register u_char *SCSI_addr = SASR;
  register u_char *SCSI_val = SCMD;
  char stat;

  stat = SCSIstat;
  if (stat != WD_ST_SELXFER) {
	SCSI_reset();
	return(-1);
  }
  return(0);
}


PRIVATE int SCSI_reset()
{
  register u_char *SCSI_addr = SASR;
  register u_char *SCSI_val = SCMD;
  char stat;
#define WD_AUX_STAT (*SCSI_addr)

  *DAWR = a3000 ? 1 : 0;		/* A3000s are fast */

  stat = peek(WD_SCSI_STAT);
  *CNTR = IEB | PDMD_SCSI;
  poke(WD_OWN_ID, 7);			/* own LUN = 7 */

  poke(WD_CMD, WD_CMD_RESET);		/* reset WD33c93 */

  receive(HARDWARE, &dummy_mess);

  *CNTR = PDMD_SCSI;
  stat = SCSIstat;
  poke(WD_TIMEOUT, 16);
  return(stat == WD_ST_RESET);
}

/*===========================================================================*
 *				HDrdwr					     *
 *===========================================================================*/

PRIVATE int HDrdwr(minor, addr, nbytes, offset, cmd)
int minor;
char *addr;
unsigned int nbytes;
unsigned long offset;
int cmd;
{
  register u_char *buf;
  int scsi_addr, lun, dev;
  int (*HDrdwr1)(), (*HDrdwr2)();
  char *save_addr = addr;

  if (a3000) {				/* A3000 requires longword alignment */
	addr = xfer_buf;		/* be sure to DMA to FASTMEM */
	if (cmd == DISK_WRITE) phys_copy(save_addr, addr, (long) nbytes);
  }

  *CLR_INT = 0;
  offset += part[minor].p_start;
  scsi_addr = minor >> 5;
  lun = (minor >> 3) & 3;
  dev = (scsi_addr == 7) ? PDMD_XT : PDMD_SCSI;

  if (dev == PDMD_XT) {
	HDrdwr1 = HDrdwr1XT;
	HDrdwr2 = HDrdwr2XT;
  } else {
	HDrdwr1 = HDrdwr1SCSI;
	HDrdwr2 = HDrdwr2SCSI;
  }

  if (dev == PDMD_XT)
	board[XT_CNTL] = XT_CNTL_DMA | XT_CNTL_INT;

  *CNTR = dev | IEB | ((cmd == DISK_WRITE) ? DDIR_WRITE : DDIR_READ) |
	(a590 ? TCEB | XT1 : 0);	/* must use TCE on a590s :-( */

  if (HDrdwr1(scsi_addr, lun, offset / SECTOR_SIZE, nbytes / SECTOR_SIZE, cmd)){
	if (dev == PDMD_XT) restore(XTlock);
	*CNTR = dev;
	return(-1);
  }
  SCSIstat = 0xFF;

  if (a590) *WTC = nbytes/2;
  *SAC = (void *)addr;

  *ST_DMA = 0;
  if (dev == PDMD_XT) restore(XTlock);

  receive(HARDWARE, &dummy_mess);

  if (!a590) {
	*FLUSH = 0;
	while (!(*ISTR & FE_FLG))
		;
  }

  *SP_DMA = 0;

  if (cmd == DISK_READ)
	invdcache();	/* after a DMA read invalidate the data cache */

  if (HDrdwr2())
	return(-1);

  *CNTR = dev;

  if (a3000 && cmd == DISK_READ) phys_copy(addr, save_addr, (long) nbytes);
  return(0);
}


/*===========================================================================*
 *				misc					     *
 *===========================================================================*/

PRIVATE setup_vars()
{
  if (a3000) {
	WTC = (unsigned long*) (board + WTC_3000);
	CNTR = board + CNTR_3000;
	SAC = (void **) (board + SAC_3000);
	SASR = board + SASR_3000;
	SCMD = board + SCMD_3000;
	ST_DMA = board + ST_DMA_3000;
	FLUSH = board + FLUSH_3000;
	CLR_INT = board + CLR_INT_3000;
	ISTR = board + ISTR_3000;
	SP_DMA = board + SP_DMA_3000;
	DAWR = board + DAWR_3000;

	TCEB = TCEB_3000;
	PDMD_SCSI = PDMD_SCSI_3000;
	IEB = IEB_3000;
	DDIR_WRITE = DDIR_WRITE_3000;
	XT1 = XT1_3000;
  } else {
	WTC = (unsigned long*) (board + WTC_590);
	CNTR = board + CNTR_590;
	SAC = (void **) (board + SAC_590);
	SASR = board + SASR_590;
	SCMD = board + SCMD_590;
	ST_DMA = board + ST_DMA_590;
	FLUSH = board + FLUSH_590;
	CLR_INT = board + CLR_INT_590;
	ISTR = board + ISTR_590;
	SP_DMA = board + SP_DMA_590;
	DAWR = board + DAWR_590;

	TCEB = TCEB_590;
	PDMD_SCSI = PDMD_SCSI_590;
	IEB = IEB_590;
	DDIR_WRITE = DDIR_WRITE_590;
	XT1 = XT1_590;
  }
  if (a2090) {				/* A2090 is almost A590/2091 */
	SASR = board + SASR_2090;
	SCMD = board + SCMD_2090;
  }
}


PRIVATE XT_connected(lun)
int lun;
{
  if (a3000 || a2090 || lun) return(0);

  return(board[XT_DATA] & board[XT_STATUS] & board[XT_SELECT] &
		board[XT_CNTL] & 0xFF) != 0xFF;
}


PRIVATE char *BtoCstr(p)		/* Convert BCPL strings to C string */
char *p;
{
  p[(*p)+1] = 0;
  return(p+1);
}


PRIVATE void readPART(dev, nr_spcyl, pb, pp)
int dev, nr_spcyl;
long pb;
struct part *pp;
{
  int i = 0;
  static header = 0;

  while (pb != -1) {
	i++; pp++;	/* skip first entry (the whole disk) */
	if (HDrdwr(dev, block, SECTOR_SIZE, (long)SECTOR_SIZE*pb, DISK_READ)){
		printf("error while reading PART list on device %d\n", dev);
		return;
	}
	if (block[0] != ID_PART) {
		printf("corrupt PART list on device %d\n", dev);
		return;
	}
	pp->p_start = block[41] * nr_spcyl * SECTOR_SIZE;
	pp->p_size = (block[42]+1) * nr_spcyl * SECTOR_SIZE - pp->p_start;
	if (header == 0) {
		header = 1;
		printf("\nMinor  Size (MB)  Name");
	}
	printf("\n%4d%8ld      %s", dev + i, pp->p_size / 1048576,
		BtoCstr(block+9));
	pb = block[4];
  }
}


PRIVATE int readRDSK(dev)
int dev;
{
  int i;

  for (i = 0; i < 16; i++) {
	if (HDrdwr(dev, block, SECTOR_SIZE, (long)SECTOR_SIZE*i, DISK_READ))
		return(0);	/* Error: no RDSK found */
	if (block[0] == ID_RDSK)
		return(1);
  }
  return(0);
}


init_dev(addr, lun)
int addr, lun;
{
  register struct part *pp;
  register int dev, i, nr_spcyl;

  dev = (addr << 5) | (lun << 3);

  pp = &part[dev];
  for (i = 0; i < 8; i++, pp++)
	pp->p_size = 0;

  pp = &part[dev];
  pp->p_size = -1;		/* the sky is the limit */

  if (readRDSK(dev)) {
	nr_spcyl = block[17] * block[18];
	if (addr == 7) {		/* XT */
		XTinfo[lun].XT_nr_cyl = block[16];
		XTinfo[lun].XT_nr_sec = block[17];
		XTinfo[lun].XT_nr_hd = block[18];
		XTinfo[lun].XT_nr_spcyl = block[17] * block[18];
	}
	pp->p_size = block[16] * block[17] * block[18] * SECTOR_SIZE;
	readPART(dev, nr_spcyl, block[7], pp);
  }
}


PUBLIC a590_int()
{
/* This routine is called whenever an external level 2 interrupt occurs. */
/* WARNING: using peek and poke right here is dangerous!! */

  register u_char *SCSI_addr = SASR;
  register u_char *SCSI_val = SCMD;
  register u_char st, wd_aux_stat;

  if (!board)
	return;

  st = *ISTR;

  if (!(st & INT_P))
	return;

  if (st & E_INT)
	*CLR_INT = 0;			/* ACK DMAC interrupt */

  if (st & P_INT) {
	if (!a3000 && (board[XT_STATUS] & XT_ST_INT)) {	/* ACK 'XT' interrupt */
		board[XT_CNTL] = 0;
	}
	wd_aux_stat = WD_AUX_STAT;
	st = peek(WD_SCSI_STAT);		/* destroys WD_AUX_STAT */
	if (wd_aux_stat & WD_AUX_INT) {		/* SCSI interrupt */
		if (st == WD_ST_DISCONN)
			return;
		SCSIstat = st;
	}
	interrupt(WINCHESTER);
  }
}
#endif
