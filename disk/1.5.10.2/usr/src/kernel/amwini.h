#define A3000_HD_BOARD	(u_char*)0x00DD0000

PRIVATE u_char *ISTR;
#define ISTR_3000	0x1f	/* DMAC Interrupt STatus Register */
#define ISTR_590	0x41
# define INT_F		0x80	/* Interrupt Follow */
# define P_INT		0x40	/* Peripheral INTerrupt */
# define E_INT		0x20	/* End-of-process INTerrupt */
# define INT_P		0x10	/* INTerrupt Pending */
# define UE_INT		0x08	/* Under-run FIFO Error INTerrupt */
# define OE_INT		0x04	/* Over-run FIFO Error INTerrupt */
# define FF_FLG		0x02	/* FIFO Full FLaG */
# define FE_FLG		0x01	/* FIFO Empty FLaG */

PRIVATE u_char *CNTR;
#define CNTR_3000	0x0b	/* DMAC CoNTRol register */
#define CNTR_590	0x43

PRIVATE u_char *DAWR;
#define DAWR_3000	0x03
#define DAWR_590	0x8f

PRIVATE u_char TCEB, PDMD_SCSI, IEB, DDIR_WRITE, XT1;
# define TCEB_3000	0x20	/* Terminal Count EnaBle */
# define TCEB_590	0x80	/* Terminal Count EnaBle */
# define PDMD_XT	0x00	/* Peripheral Devive MoDe */
# define PDMD_SCSI_3000	0x08
# define PDMD_SCSI_590	0x20
# define IEB_3000	0x04	/* Interrupt Enable Bit */
# define IEB_590	0x10	/* Interrupt Enable Bit */
# define DDIR_READ	0x00	/* Data Direction */
# define DDIR_WRITE_3000 0x2
# define DDIR_WRITE_590	0x08
# define XT1_3000	0x00	/* Quick fix for 3000 support */
# define XT1_590	0x01

PRIVATE unsigned long *WTC;
#define WTC_3000	0x04	/* DMAC Word Transfer Counter */
#define WTC_590		0x80
PRIVATE void **SAC;
#define SAC_3000	0x0c	/* DMAC Address Register (32bits alligned) */
#define SAC_590		0x84
PRIVATE u_char *SASR, *SCMD, *ST_DMA, *SP_DMA, *CLR_INT, *FLUSH;
#define SASR_3000	0x41	/* (0x49?) SCSI aux st reg (r)/ reg sel (w) */
#define SASR_2090	0x61
#define SASR_590	0x91
/*efine SASRW	0x48		** Write as long for 68040 (3000 only?) */
#define SCMD_3000	0x43	/* where all other registers appear */
#define SCMD_2090	0x63
#define SCMD_590	0x93
#define ST_DMA_3000	0x13	/* DMAC Start DMA */
#define ST_DMA_590	0xE1
#define SP_DMA_3000	0x3f	/* DMAC Stop DMA */
#define SP_DMA_590	0xE3
#define CLR_INT_3000	0x1b	/* DMAC Clear Interrupt */
#define CLR_INT_590	0xE5
#define FLUSH_3000	0x17	/* DMAC FLUSH DMA FIFO */
#define FLUSH_590	0xE9

/* IBM 'XT' interface. */

#define XT_DATA		0xA1	/* 'XT' controller data register */
# define XT_CMD_RECAL	0x01	/* Recalibrate the drive */
# define XT_CMD_SENSE	0x03	/* Get the controller's status */
# define XT_CMD_READ	0x08	/* Read data */
# define XT_CMD_WRITE	0x0A	/* Write data */
# define XT_CMD_SEEK	0x0B	/* Seek */
#define XT_STATUS	0xA3	/* 'XT' controller status register */
# define XT_ST_REQ	0x01	/* Request bit */
# define XT_ST_INPUT	0x02	/* Set if controller is writing to cpu */
# define XT_ST_BUS	0x04	/* Command/status bit */
# define XT_ST_BUSY	0x08	/* Busy */
# define XT_ST_INT	0x20	/* Interrupt generated ?? */
#define XT_SELECT	0xA5	/* 'XT' controller select port */
# define XT_SEL_SIZE	0x01	/* 0 = 20Mb, 1 = 40Mb or so XXX */
#define XT_CNTL		0xA7	/* winchester disk controller dma register */
# define XT_CNTL_DMA	0x01	/* Command with dma */
# define XT_CNTL_INT	0x02	/* Command with interrupt */


/* Western Digital 33c92/93 SCSI controller registers */

/* #define WD_AUX_STAT		/* Auxilary status register */
# define WD_AUX_INT	0x80	/* INTerrupt pending */
# define WD_AUX_LCI	0x40	/* Last Command Ignored */
# define WD_AUX_BSY	0x20	/* BuSY */
# define WD_AUX_CIP	0x10	/* Command In Progress */
# define WD_AUX_PE	0x02	/* Parity Error */
# define WD_AUX_DBR	0x01	/* Data Buffer Ready */

#define WD_OWN_ID	0x00	/* SCSI bus address of WD33c92/93 */

#define WD_CONTROL	0x01
# define WD_CNTL_DMA	0x80	/* use DMA for SCSI data tranfer */
# define WD_CNTL_WDB	0x40	/* use DBA (Direct Bus Access) for data xfer */
# define WD_CNTL_HA	0x02	/* Halt on Attention */
# define WD_CNTL_HPE	0x01	/* Halt on Parity Error */

#define WD_TIMEOUT	0x02	/* Select/Reselect timeout */
#define WD_CDB		0x03	/* 1st byte of Command Descriptor Block */
# define WD_CDB_FORMAT	0x04	/* SCSI format command */
# define WD_CDB_READ	0x08	/* SCSI read command */
# define WD_CDB_WRITE	0x0A	/* SCSI write command */
# define WD_CDB_EX_RD	0x28	/* SCSI extended read command */
# define WD_CDB_EX_WR	0x2A	/* SCSI extended write command */

#define WD_TARGET_LUN	0x0F	/* must be set before select command */
#define WD_CMD_PHASE	0x10	/* current command phase */
#define WD_SYNC_XFER	0x11	/* used for synchronous xfer only */
#define WD_XCNT_H	0x12	/* number of data bytes for send/receive (MSB) */
#define WD_XCNT_M	0x13
#define WD_XCNT_L	0x14
#define WD_DEST_ID	0x15	/* SCSI addr of device to be selected */
#define WD_SRC_ID	0x16	/* SCSI addr of device that selected us */
#define WD_SCSI_STAT	0x17	/* SCSI status. See WD documentation */
# define WD_ST_RESET	0x00	/* SCSI status after RESET */
# define WD_ST_SELXFER	0x16	/* SCSI status after SELECT-AND-TRANSFER */
# define WD_ST_DISCONN	0x85	/* SCSI status after DISCONNECT */

#define WD_CMD		0x18	/* Command register */
# define WD_CMD_SBT	0x80	/* Single-Byte transfer (bit) */
# define WD_CMD_RESET	0x00	/* Reset WD33c92/93 */
# define WD_CMD_ABORT	0x01	/* Abort selection process */
# define WD_CMD_SELXFER	0x09	/* Select target and transfer data */

#define WD_DATA		0x19	/* Data register, used for programmed I/O */
