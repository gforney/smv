#ifndef STDIO_M_H_DEFINED
#define STDIO_M_H_DEFINED

#include <stddef.h>
#include <stdio.h>
#include "options_common.h"

typedef struct {
  char *file;
  int filetype;
  FILE *stream;
  unsigned char *buffer_loc, *buffer_beg, *buffer_end;
  float time_input, time_wrapup;
  FILE_SIZE nbuffer, nread;
} FILE_m;

#define PASS_m 0
#define FAIL_m 1

#ifndef FFALSE
#define FFALSE 0
#endif

#define M_FILE   0
#define M_BUFFER 1
#define M_MEMMAP 2

#ifndef FORTREAD_m
#define FORTREAD_m(a,b,c,d) do { \
  size_t fortread_count = (c); \
  fseek_m((d), 4, SEEK_CUR); \
  returncode = (fread_m((a), (b), fortread_count, (d)) == fortread_count); \
  fseek_m((d), 4, SEEK_CUR); \
} while(0)
#endif
#ifndef FORTREAD_mv
#define FORTREAD_mv(a,b,c,d) do { \
  size_t fortread_count = (c); \
  fseek_m((d), 4, SEEK_CUR); \
  returncode = (fread_mv((a), (b), fortread_count, (d)) == fortread_count); \
  fseek_m((d), 4, SEEK_CUR); \
} while(0)
#endif

void   fclose_m(FILE_m **stream_m);
int    feof_m(FILE_m *stream_m);
FILE_m *fopen_m(FILE_m *stream_m_in, char *file, char *mode);
size_t fread_m(void *ptr, size_t size, size_t nmemb, FILE_m *stream_m);
size_t fread_mv(void **ptr, size_t size, size_t nmemb, FILE_m *stream_m);
int    fseek_m(FILE_m *stream_m, long int offset, int whence);
long   int ftell_m(FILE_m *stream_m);
void   rewind_m(FILE_m *stream_m);
#endif
