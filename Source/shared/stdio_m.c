#include "options_common.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "stdio_m.h"
#include "file_util.h"
#include "dmalloc.h"

/* ------------------ GetFileBuffer ------------------------ */

static int GetFileBuffer(FILE_m *stream_m, char *file, FILE_SIZE nfilesize, FILE_SIZE *nread){
  FILE_SIZE nbuffer = stream_m->nbuffer;
  FILE *stream;

  *nread = 0;
  if(nfilesize<=nbuffer)return 1;
  stream = FOPEN(file, "rb");
  if(stream==NULL)return 0;
  if((nbuffer>0 && FSEEK(stream, nbuffer, SEEK_SET)!=0) ||
     NewResizeMemory(stream_m->buffer_beg, nfilesize)==0){
    fclose(stream);
    return 0;
  }
  *nread = fread(stream_m->buffer_beg+nbuffer, 1, nfilesize-nbuffer, stream);
  fclose(stream);
  return *nread==nfilesize-nbuffer;
}

/* ------------------ fopen_m ------------------------ */

FILE_m *fopen_m(FILE_m *stream_m_in, char *file, char *mode){
  FILE_m *stream_m = NULL;
  FILE *stream;
  unsigned char *buffer;
  char  *m_file=NULL;
  FILE_SIZE nbuffer, nread=0;

  if(file==NULL||strlen(file)==0||mode==NULL)return NULL;
  if(strcmp(mode, "rb")!=0&&strcmp(mode, "rbm")!=0)return NULL;

  if(stream_m_in == NULL){
    if(NewMemory((void **)&m_file, strlen(file) + 1) == 0)return NULL;
    if(NewMemory((void **)&stream_m, sizeof(FILE_m)) == 0){
      FREEMEMORY(m_file);
      return NULL;
    }
    stream_m->filetype = M_FILE;
    if(strcmp(mode, "rbm") == 0)stream_m->filetype = M_BUFFER;
    stream_m->buffer_loc = NULL;
    stream_m->buffer_beg = NULL;
    stream_m->buffer_end = NULL;
    strcpy(m_file, file);
    stream_m->file    = m_file;
    stream_m->stream  = NULL;
    stream_m->nbuffer = 0;
    stream_m->nread   = 0;
  }
  else{
    stream_m = stream_m_in;
    m_file = stream_m->file;
  }

  if(strcmp(mode, "rb")==0){    // not mode rbm so use regular IO
    stream = FOPEN(file, "rb");
    if(stream==NULL){
      if(stream_m_in==NULL)fclose_m(&stream_m);
      return NULL;
    }
    stream_m->stream = stream;
    stream_m->time_input = 0.0;
    return stream_m;
  }

  nbuffer = GetFileSizeSMV(file);
  if(nbuffer<stream_m->nbuffer){
    fprintf(stderr, "***error: %s decreased in size from %llu to %llu bytes. Restart Smokeview.\n",
            file, (unsigned long long)stream_m->nbuffer, (unsigned long long)nbuffer);
    stream_m->nread = 0;
    return NULL;
  }

  START_TIMER(stream_m->time_input);
  int ok = nbuffer>0 && GetFileBuffer(stream_m, file, nbuffer, &nread);
  STOP_TIMER(stream_m->time_input);

  if(!ok){
    if(stream_m_in==NULL)fclose_m(&stream_m);
    else{
      // A resize may have moved the buffer before a failed read.
      stream_m->buffer_loc = stream_m->buffer_beg;
      stream_m->buffer_end = stream_m->buffer_beg + stream_m->nbuffer;
      stream_m->nread = 0;
    }
    return NULL;
  }

  buffer = stream_m->buffer_beg;
  stream_m->buffer_loc = buffer;
  stream_m->buffer_beg = buffer;
  stream_m->buffer_end = buffer+nbuffer;
  stream_m->nbuffer    = nbuffer;
  stream_m->nread      = nread;
  stream_m->file       = m_file;
  stream_m->stream     = NULL;
  return stream_m;
}

/* ------------------ fclose_m ------------------------ */

void fclose_m(FILE_m **stream_mptr){
  FILE_m *stream_m;

  stream_m = *stream_mptr;
  if(stream_m==NULL)return;
  if(stream_m->stream!=NULL)fclose(stream_m->stream);
  FREEMEMORY(stream_m->buffer_beg);
  FREEMEMORY(stream_m->file);
  FREEMEMORY(stream_m);
  *stream_mptr = NULL;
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
  size_t remaining;

  if(stream_m->stream!=NULL)return 0;
  if(stream_m->buffer_loc<stream_m->buffer_beg || stream_m->buffer_loc>stream_m->buffer_end)return 0;
  remaining = stream_m->buffer_end-stream_m->buffer_loc;
  if(size>0 && nmemb>remaining/size)return 0;
  *ptr = stream_m->buffer_loc;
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
 
