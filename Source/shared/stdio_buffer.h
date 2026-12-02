#ifndef STDIO_BUFFER_H_DEFINED
#define STDIO_BUFFER_H_DEFINED

#include <stdio.h>
#include "options_common.h"

/* --------------------------  _filedata ------------------------------------ */

#define FILEBUFFER               FILE
#define FILE_ASCII  0
#define FILE_BINARY 1
typedef struct _filedata {
  int mode;
  char *buffer, **lines;
  int iline, nlines;
  FILE_SIZE pos, filesize;
} filedata;

/* --------------------------  bufferstreamdata ------------------------------------ */

typedef struct bufferstreamdata{
  FILE *stream, *stream1, *stream2;
  filedata *fileinfo;
} bufferstreamdata;

/* --------------------------  _readbufferdata ------------------------------------ */

typedef struct _readbufferdata {
  char *filename, *buffer;
  int start, size, returnval;
} readbufferdata;

EXTERNCPP void              ReadBufferi(readbufferdata *readbufferi);
EXTERNCPP bufferstreamdata *GetSMVBuffer(char *file);
EXTERNCPP bufferstreamdata *CopySMVBuffer(bufferstreamdata *stream_in);
EXTERNCPP bufferstreamdata *AppendFileBuffer(bufferstreamdata *stream, char *file2);
EXTERNCPP void              fclose_txt_buffer(filedata *fileinfo);
EXTERNCPP int               feof_txt_buffer(filedata *fileinfo);
EXTERNCPP char             *fgets_txt_buffer(filedata *fileinfo, char *buffer, int size);
EXTERNCPP void              rewind_txt_buffer(filedata *fileinfo);
EXTERNCPP filedata         *fopen_txt_buffer(char *filename, char *mode, int nthreads, int use_multihread);

#endif
