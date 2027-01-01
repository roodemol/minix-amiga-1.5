/* format.c - an AmigaMINIX format utility.  Author: Raymond Michiels */

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <stdio.h>
#include <limits.h>

#define CYL_SIZE (9 * 1024)		/* should depend on device */
#define FLOPPY		(512 + 8)	/* double sided floppies only */
#define FORMAT_DEV_BIT	128
#define pexit(x) if(1) {perror(x);exit(1);}

char *buffer, dev_fmt[PATH_MAX];
extern int errno;

catchsig()
{
  if (unlink(dev_fmt) < 0)
	pexit("unlink");
  printf("\rFormatting aborted.  \n");
  exit(0);
}

usage(s)
char *s;
{
  printf("Usage: %s 0|1|2|3\n", s);
  exit(1);
}


main(argc, argv)
int argc;
char *argv[];
{
  int fd, num, cyl = 0;

  if (argc != 2) usage(argv[0]);

  num = argv[1][strlen(argv[1])-1];
  if (num < '0' || num > '3') usage(argv[0]);
  num -= '0';

  if (!(buffer = (char *) malloc(CYL_SIZE))) {
  	printf("Couldn't allocate %d bytes\n", CYL_SIZE);
  	exit(1);
  }
  printf("Insert disk to be initialized in drive %d and press RETURN", num);
  fflush(stdout);
  read(0, buffer, 1);

  signal(SIGINT, catchsig);
  signal(SIGTERM, catchsig);
  signal(SIGQUIT, catchsig);

  (void) tmpnam(dev_fmt);
  if (mknod(dev_fmt, S_IFCHR | S_IWUSR, FLOPPY + num + FORMAT_DEV_BIT, 0) < 0)
  	pexit("mknod");

  if ((fd = open(dev_fmt, O_WRONLY)) < 0)
  	pexit("open");
  do {
  	printf("\rFormatting cyl %d", cyl++);
  	fflush(stdout);
  } while (write(fd, buffer, CYL_SIZE) == CYL_SIZE);
  printf("\rFormatting done.    \n");

  (void) unlink(dev_fmt);
}
