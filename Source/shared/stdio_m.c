#include "options_common.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "stdio_m.h"
#include "file_util.h"
#include "dmalloc.h"

/* ------------------ GetFileBuffer ------------------------ */

unsigned char *GetFileBuffer(char *file, unsigned char *buffer, FILE_SIZE nbuffer){
  FILE_SIZE nfilesize;
  unsigned char *newbuffer=NULL;

  if(file == NULL)return NULL;
  nfilesize = GetFileSizeSMV(file);
  if(nfilesize == 0)return NULL;
  if(buffer == NULL){
    NewMemory((void **)&newbuffer, nfilesize);
    nbuffer = 0;
  }
  else{
    if(nfilesize > nbuffer){
      newbuffer = buffer;
      ResizeMemory((void **)&newbuffer, nfilesize);
    }
    else{
      return buffer;
    }
  }
  FILE *stream = NULL;

  stream = FOPEN(file, "rb");
  if(stream==NULL)return NULL;
  if(nbuffer>0)fseek(stream, nbuffer, SEEK_SET);
  fread(newbuffer+nbuffer, (FILE_SIZE)1, (FILE_SIZE)(nfilesize-nbuffer), stream);
  fclose(stream);
  return newbuffer;
}

/* ------------------ fopen_m ------------------------ */

FILE_m *fopen_m(FILE_m *stream_m_in, char *file, char *mode){
  FILE_m *stream_m = NULL;
  FILE *stream;
  unsigned char *buffer;
  char  *m_file=NULL;
  FILE_SIZE nbuffer;

  if(file==NULL||strlen(file)==0||mode==NULL)return NULL;
  if(strcmp(mode, "rb")!=0&&strcmp(mode, "rbm")!=0)return NULL;

  if(stream_m_in == NULL){
    if(NewMemory((void **)&m_file, strlen(file) + 1) == 0)return NULL;
    if(NewMemory((void **)&stream_m, sizeof(FILE_m)) == 0){
      FREEMEMORY(m_file);
      return NULL;
    }
    stream_m->buffer_loc = NULL;
    stream_m->buffer_beg = NULL;
    stream_m->buffer_end = NULL;
    strcpy(m_file, file);
    stream_m->file = m_file;
    stream_m->stream = NULL;
    stream_m->nbuffer = 0;
  }
  else{
    stream_m = stream_m_in;
  }

  if(strcmp(mode, "rb")==0){    // not mode rbm so use regular IO
    stream = FOPEN(file, "rb");
    if(stream==NULL)return NULL;
    stream_m->stream = stream;
    return stream_m;
  }

  nbuffer = GetFileSizeSMV(file);

  if(nbuffer<=0){            // file is empty so abort
    FREEMEMORY(stream_m);
    FREEMEMORY(m_file);
    return NULL;
  }

  buffer = GetFileBuffer(file, stream_m->buffer_loc , stream_m->nbuffer);
  if(buffer == NULL)return NULL;

  stream_m->buffer_loc = buffer;
  stream_m->buffer_beg = buffer;
  stream_m->buffer_end = buffer+nbuffer;
  stream_m->nbuffer    = nbuffer;
  stream_m->file       = m_file;
  stream_m->stream     = NULL;
  return stream_m;
}

/* ------------------ fopen_b ------------------------ */

FILE_m *fopen_b(char *file, unsigned char *buffer, size_t nbuffer, char *mode){
  FILE_m *stream_m = NULL;
  char *m_file;

  if(file == NULL || strlen(file) == 0 || mode == NULL || strlen(mode) < 2)return NULL;
  if(strcmp(mode, "rb") !=0)return NULL;

  if(NewMemory((void **)&m_file, strlen(file) + 1) == 0){ // memory allocation failed so abort
    return NULL;
  }
  strcpy(m_file, file);

  if(NewMemory((void **)&stream_m, sizeof(FILE_m)) == 0){
    FREEMEMORY(m_file);
    return NULL;
  }
  assert((buffer == NULL && nbuffer == 0) || (buffer != NULL && nbuffer >= 0));
  stream_m->buffer_loc = buffer;
  stream_m->buffer_beg = buffer;
  stream_m->buffer_end = buffer;
  if(buffer != NULL)stream_m->buffer_end = buffer + nbuffer;
  stream_m->file       = m_file;
  if(buffer == NULL){
    stream_m->stream = FOPEN(file, mode);
    if(stream_m->stream == NULL){
      FREEMEMORY(stream_m);
      FREEMEMORY(m_file);
    }
  }
  else{
    stream_m->stream = NULL;
  }
  return stream_m;
}

/* ------------------ fclose_b ------------------------ */

void fclose_b(FILE_m *stream_m){
  if(stream_m == NULL)return;
  if(stream_m->stream == NULL){
    FREEMEMORY(stream_m->file);
    FREEMEMORY(stream_m);
  }
  else{
    fclose(stream_m->stream);
  }
}

/* ------------------ fclose_m ------------------------ */

void fclose_m(FILE_m *stream_m){
  if(stream_m==NULL)return;
  if(stream_m->stream==NULL){
    FREEMEMORY(stream_m->buffer_beg);
    FREEMEMORY(stream_m->file);
    FREEMEMORY(stream_m);
  }
  else{
    fclose(stream_m->stream);
  }
}

/* ------------------ fread_m ------------------------ */

size_t fread_m(void *ptr, size_t sizeval, size_t nvals, FILE_m *stream_m){
  size_t return_val=0;

  if(stream_m->stream==NULL){
    unsigned char *buffer_end;

    buffer_end = stream_m->buffer_loc + sizeval*nvals;
    if(buffer_end-stream_m->buffer_end>0){
      stream_m->buffer_loc = buffer_end;
      return 0;
    }
    memcpy(ptr, stream_m->buffer_loc , sizeval*nvals);
    stream_m->buffer_loc = buffer_end;
    return_val = nvals;
  }
  else{
    return_val =  fread(ptr, sizeval, nvals, stream_m->stream);
  }
  return return_val;
}

/* ------------------ fread_mv ------------------------ */

size_t fread_mv(void **ptr, size_t size, size_t nmemb, FILE_m *stream_m){
  if(stream_m->stream!=NULL)return 0;
  *ptr= stream_m->buffer_loc;
  stream_m->buffer_loc += size*nmemb;
  return nmemb;
}

/* ------------------ feof_m ------------------------ */

int feof_m(FILE_m *stream_m){
  if(stream_m->stream!=NULL){
    int return_code;

    return_code = feof(stream_m->stream);
    if(return_code!=PASS_m)return_code = FAIL_m;
    return return_code;
  }
  if(stream_m->buffer_loc -stream_m->buffer_end>=0)return FAIL_m;
  return PASS_m;
}

  /* ------------------ fseek_m ------------------------ */

int fseek_m(FILE_m *stream_m, long int offset, int whence){
  int return_val = PASS_m;

  if(stream_m->stream==NULL){
    switch(whence){
    case SEEK_SET:
      stream_m->buffer_loc = stream_m->buffer_beg+offset;
      break;
    case SEEK_CUR:
      stream_m->buffer_loc += offset;
      break;
    case SEEK_END:
      stream_m->buffer_loc = stream_m->buffer_end + offset;
      break;
    default:
      assert(FFALSE);
      break;
    }
    if(stream_m->buffer_loc < stream_m->buffer_beg || stream_m->buffer_loc >= stream_m->buffer_end)return_val = FAIL_m;
  }
  else{
    return_val = fseek(stream_m->stream, offset, whence);
  }
  return return_val;
}

/* ------------------ fseek_m_long ------------------------ */

int fseek_m_long(FILE_m *stream_m, long long offset, int whence){
  int return_val = PASS_m;

  if(stream_m->stream == NULL){
    switch(whence){
    case SEEK_SET:
      stream_m->buffer_loc = stream_m->buffer_beg + offset;
      break;
    case SEEK_CUR:
      stream_m->buffer_loc += offset;
      break;
    case SEEK_END:
      stream_m->buffer_loc = stream_m->buffer_end + offset;
      break;
    default:
      assert(FFALSE);
      break;
    }
    if(stream_m->buffer_loc - stream_m->buffer_beg < 0 || stream_m->buffer_loc - stream_m->buffer_end >= 0)return_val = FAIL_m;
  }
  else{
    return_val = fseek(stream_m->stream, offset, whence);
  }
  return return_val;
}

/* ------------------ ftell_m ------------------------ */

long int ftell_m(FILE_m *stream_m){
  long int return_val;

  if(stream_m->stream==NULL){
    return_val = stream_m->buffer_loc -stream_m->buffer_beg;
    if(return_val<0||return_val>stream_m->buffer_end-stream_m->buffer_beg)return_val = -1L;
  }
  else{
    return_val = FTELL(stream_m->stream);
  }
  return return_val;
}

/* ------------------ rewind_m ------------------------ */

void rewind_m(FILE_m *stream_m){
  if(stream_m->stream==NULL){
    stream_m->buffer_loc = stream_m->buffer_beg;
  }
  else{
    rewind(stream_m->stream);
  }
}

/* ------------------ fgets_m ------------------------ */

char *fgets_m(char *str, int num, FILE_m *stream_m){
  char *str_base=str;
  int i;

  if(stream_m->stream!=NULL)return fgets(str, num, stream_m->stream);  // use regular io routine
  if(stream_m->buffer_loc -stream_m->buffer_end>=0)return NULL;             // past eof

  for(i = 0; i<num; i++){
    char c;
    int nl = 10;

    if(i==num-1||stream_m->buffer_loc -stream_m->buffer_end>=0){
      *str = 0;
      if(i==num-1)break;        // filled up buffer, advance past next nl
      return str_base;          // past eof, exit
    }

    c = *(stream_m->buffer_loc)++;
    *str++ = c;                 // copy character
    if(c==nl||c==0){            // terminate string and advance past next nl
      *str = 0;
      break;
    }
  }
  for(;;){                      // advance past next nl or to eof
    char c;
    int nl = 10;

    c = *(stream_m->buffer_loc)++;
    if(c==nl||stream_m->buffer_loc -stream_m->buffer_end>=0)break;
  }
  return str_base;
}
