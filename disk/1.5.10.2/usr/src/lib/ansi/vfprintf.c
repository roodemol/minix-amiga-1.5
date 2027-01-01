#include <lib.h>
#include <stdarg.h>	/* need ANSI variable argument header //pao */
#include <stdio.h>

int vfprintf(file, fmt, args)	/* returns int's, not void //pao */
FILE *file;
_CONST char *fmt;
va_list args;
{
  _doprintf(file, fmt, args);
  return(TRUE);		/* fake number of char's written //pao */
}
