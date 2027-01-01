#include "options_common.h"
#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <share.h>
#endif
#include "dmalloc.h"
#include "datadefs.h"
#include "getdata.h"
#include "string_util.h"
#include "file_util.h"
#include <ctype.h>
#include <errno.h>
#ifdef __STDC_VERSION__
#if __STDC_VERSION__ >= 201112L
#include <limits.h>
#endif
#endif

// As with the Fortran code preceding this, it is assumed that a float is 4
// bytes for serialization/deserialization purposes. With C11 we can check this
// using static assertions.
#ifdef __STDC_VERSION__
#if __STDC_VERSION__ >= 201112L
_Static_assert(CHAR_BIT == 8, "getdata.c assumes that CHAR_BIT == 8");
_Static_assert(sizeof(float) == 4, "getdata.c assumes that float is 4 bytes");
#endif
#endif

/* ------------------ fortread ------------------------ */

int fortread(void *ptr, size_t size, size_t count, FILE *file){
  // TODO: check endianess, currently little-endian is assumed
  // Read record header
  uint32_t header = 0;
  size_t header_read = fread(&header, sizeof(header), 1, file);
  if(header_read == 0){
    if(feof(file)){
      return -1;
    } else{
      fprintf(stderr, "Value of errno: %d\n", errno);
      fprintf(stderr, "Error reading from file: %s\n", strerror(errno));
    }
  }
  if(header_read != 1) return 1;
  if(header != (size * count)){
    // TODO: need to decide if we should accept larger than expected records.
    fprintf(stderr, "Expected record of %zu bytes, found one of %u bytes\n",
            size * count, header);
    return 2;
  }

  size_t data_read = fread(ptr, size, count, file);
  if(data_read != count) return 3;

  // Read record trailer
  uint32_t trailer = 0;
  size_t trailer_read = fread(&trailer, sizeof(trailer), 1, file);
  if(trailer_read != 1) return 4;
  if(trailer != (size * count)) return 5;
  assert(data_read == count);
  assert(trailer == (size * count));
  return 0;
}

/* ------------------ fortwrite ------------------------ */

int fortwrite(void *ptr, size_t size, size_t count, FILE *file){
  // TODO: check endianess
  // Read record header
  uint32_t header = size * count;
  size_t header_written = fwrite(&header, sizeof(header), 1, file);
  if(header_written == 0){
    fprintf(stderr, "Value of errno: %d\n", errno);
    fprintf(stderr, "Error writing to file: %s\n", strerror(errno));
  }
  if(header_written != 1) return 1;

  size_t data_written = fwrite(ptr, size, count, file);
  if(data_written != count) return 3;

  // Write record trailer
  uint32_t trailer = size * count;
  size_t trailer_written = fwrite(&trailer, sizeof(trailer), 1, file);
  if(trailer_written != 1) return 4;
  assert(header == (size * count));
  assert(data_written == count);
  assert(trailer == (size * count));
  return 0;
}

/* ------------------ getzonesize ------------------------ */

void getzonesize(const char *zonefilename, int *nzonet, int *nrooms,
                 int *nfires, int *error){
  int version;
  float dummy;
  int exit_all;

  *error = 0;

  FILE *file;
  file = FOPEN(zonefilename, "rb");

  if(file == NULL){
    fprintf(stderr, " The zone file name, %s does not exist\n", zonefilename);
    *error = 1;
    return;
  }

  *nzonet = 0;
  *error = fortread(&version, sizeof(version), 1, file);
  if(*error == 0) fortread(&nrooms, sizeof(nrooms), 1, file);
  if(*error == 0) fortread(&nfires, sizeof(nfires), 1, file);
  if(*error != 0){
    *error = 0;
    rewind(file);
    return;
  }
  while(1){
    exit_all = 0;
    *error = fortread(&dummy, sizeof(dummy), 1, file);
    if(*error != 0){
      *error = 0;
      break;
    }
    uint32_t dummies[4];

    int i;
    for(i = 0; i < *nrooms; i++){
      *error = fortread(dummies, sizeof(*dummies), 4, file);
      if(*error == 0) continue;
      *error = 0;
      exit_all = 1;
      break;
    }
    if(exit_all == 1) break;
    // TODO: technically float is not fixed width here.
    float fdummies[2];
    for(i = 0; i < *nfires; i++){
      *error = fortread(fdummies, sizeof(*fdummies), 2, file);
      if(*error == 0) continue;
      *error = 0;
      exit_all = 1;
      break;
    }
    if(exit_all == 1) break;
    (*nzonet)++;
  }
  fclose(file);
}

/* ------------------ GetSliceFileDirection ------------------------ */

void GetSliceFileDirection(int is1, int *is2ptr, int *iis1ptr, int *iis2ptr, int js1, int *js2ptr, int ks1, int *ks2ptr, int *idirptr, int *joffptr, int *koffptr, int *volsliceptr){
  int nxsp, nysp, nzsp;
  int imin;

  nxsp = *is2ptr + 1 - is1;
  nysp = *js2ptr + 1 - js1;
  nzsp = *ks2ptr + 1 - ks1;
  *joffptr = 0;
  *koffptr = 0;
  *volsliceptr = 0;
  *iis1ptr = is1;
  *iis2ptr = *is2ptr;
  if(is1 != *is2ptr && js1 != *js2ptr && ks1 != *ks2ptr){
    *idirptr = 1;
    *is2ptr = is1;
    *volsliceptr = 1;
    return;
  }
  imin = MIN(nxsp, nysp);
  imin = MIN(imin, nzsp);
  if(nxsp == imin){
    *idirptr = 1;
    *is2ptr = is1;
  }
  else if(nysp == imin){
    *idirptr = 2;
    *js2ptr = js1;
  }
  else{
    *idirptr = 3;
    *ks2ptr = ks1;
  }
  if(is1 == *is2ptr && js1 == *js2ptr){
    *idirptr = 1;
    *joffptr = 1;
  }
  else if(is1 == *is2ptr && ks1 == *ks2ptr){
    *idirptr = 1;
    *koffptr = 1;
  }
  else if(js1 == *js2ptr && ks1 == *ks2ptr){
    *idirptr = 2;
    *koffptr = 1;
  }
}

/* ------------------ openpart ------------------------ */

FILE *openpart(const char *partfilename, int *error){
  *error = 0;
  FILE *file = FOPEN(partfilename, "rb");
  if(file == NULL){
    *error = 1;
  }
  return file;
}

/* ------------------ closefortranfile ------------------------ */

void closefortranfile(FILE *unit){
  fclose(unit);
  return;
}

/* ------------------ getpartheader1 ------------------------ */

void getpartheader1(FILE *file, int *nclasses, int *fdsversion, int *size){
  int one;

  fortread(&one, sizeof(one), 1, file);
  fortread(fdsversion, sizeof(*fdsversion), 1, file);
  fortread(nclasses, sizeof(*nclasses), 1, file);

  *size = 12;

  return;
}

/* ------------------ getpartheader2 ------------------------ */

void getpartheader2(FILE *file, int nclasses, int *nquantities, int *size){
  char clabel[31] = {0};

  *size = 0;

  int i;
  for(i = 0; i < nclasses; i++){
    int t[2] = {0};
    fortread(t, sizeof(*t), 2, file);
    nquantities[i] = t[0];
    *size += 4 + 2 * nquantities[i] * (4 + 30 + 4);

    int j;
    for(j = 0; j < nquantities[i]; j++){
      fortread(clabel, 30, 1, file);
      fortread(clabel, 30, 1, file);
    }
  }

  return;
}

/* ------------------ getpartdataframe ------------------------ */

void getpartdataframe(FILE *file, int nclasses, int *nquantities, int *npoints,
                      float *time, int *tagdata, float *pdata, int *size,
                      int *error){
  int nparticles;

  *size = 0;
  int pstart = 0;
  int tagstart = 0;
  *error = 0;
  *error = fortread(time, sizeof(*time), 1, file);
  *size = 4;
  if(*error != 0) return;

  int i;
  for(i = 0; i < nclasses; i++){
    *error = fortread(&nparticles, sizeof(nparticles), 1, file);
    if(*error != 0) return;
    npoints[i] = nparticles;

    // get the particle data
    int nvalues = 3 * nparticles;
    *error = fortread(&pdata[pstart], sizeof(*pdata), nvalues, file);
    if(*error != 0) return;
    pstart += nvalues;

    // get tag data
    int ntagvalues = tagstart + nparticles;
    *error = fortread(&tagdata[tagstart], sizeof(*tagdata), ntagvalues, file);
    if(*error != 0) return;
    tagstart += ntagvalues;

    if(nquantities[i] > 0){
      int nvalues2 = nparticles * nquantities[i];
      *error = fortread(&pdata[pstart], sizeof(*pdata), nvalues2, file);
      if(*error != 0) return;
      pstart += nvalues2;
    }
    *size += 4 + (4 * 3 * nparticles) + 4 * nparticles +
             4 * nparticles * nquantities[i];
  }
  *error = 0;
  return;
}

/* ------------------ getzonedata ------------------------ */

void getzonedata(const char *zonefilename, int *nzonet, int *nrooms,
                 int *nfires, float *zonet, float *zoneqfire, float *zonepr,
                 float *zoneylay, float *zonetl, float *zonetu, int *error){
  int ii, ii2, idummy, version;
  float qdot;

  FILE *file = FOPEN(zonefilename, "rb");
  if(file == NULL){
    fprintf(stderr, " The zone file name, %s does not exist\n", zonefilename);
    *error = 1;
    return;
  }
  *error = fortread(&version, sizeof(version), 1, file);
  *error = fortread(&idummy, sizeof(idummy), 1, file);
  *error = fortread(&idummy, sizeof(idummy), 1, file);
  ii = 0;
  ii2 = 0;

  int j;
  for(j = 0; j < *nzonet; j++){
    *error = fortread(&zonet[j], sizeof(zonet[j]), 1, file);

    int i;
    for(i = 0; i < *nrooms; i++){
      float zonevals[4];
      *error = fortread(zonevals, sizeof(*zonevals), 4, file);
      zonepr[ii] = zonevals[0];
      zoneylay[ii] = zonevals[1];
      zonetl[ii] = zonevals[2];
      zonetu[ii] = zonevals[3];
      ii++;
      if(*error != 0){
        *error = 1;
        *nzonet = j;
        fclose(file);
        return;
      }
    }
    for(i = 1; i <= *nfires; i++){
      ii2 = ii2 + 1;
      float qdot_arr[2];
      *error = fortread(&qdot_arr, sizeof(*qdot_arr), 2, file);
      qdot = qdot_arr[1];
      zoneqfire[ii2] = qdot;
      if(*error != 0){
        *error = 1;
        *nzonet = j - 1;
        fclose(file);
        return;
      }
    }
  }

  fclose(file);
  return;
}

/* ------------------ writeslicedata ------------------------ */

void writeslicedata(const char *slicefilename, int is1, int is2, int js1,
                    int js2, int ks1, int ks2, float *qdata, float *times,
                    int ntimes, int redirect_flag){
  char longlbl[31] = {0};
  char shortlbl[31] = {0};
  char unitlbl[31] = {0};
  int nframe;
  int nxsp, nysp, nzsp;

  FILE *file = FOPEN(slicefilename, "wb");

  strncpy(longlbl, " ", 30);
  strncpy(shortlbl, " ", 30);
  strncpy(unitlbl, " ", 30);

  fortwrite(longlbl, 30, 1, file);
  fortwrite(shortlbl, 30, 1, file);
  fortwrite(unitlbl, 30, 1, file);

  uint32_t ijk[6] = {0};
  ijk[0] = is1;
  ijk[1] = is2;
  ijk[2] = js1;
  ijk[3] = js2;
  ijk[4] = ks1;
  ijk[5] = ks2;
  fortwrite(ijk, sizeof(*ijk), 6, file);

  nxsp = is2 + 1 - is1;
  nysp = js2 + 1 - js1;
  nzsp = ks2 + 1 - ks1;
  nframe = nxsp * nysp * nzsp;
  if(redirect_flag == 0) fprintf(stderr, "output slice data to %s\n", slicefilename);
  int i;
  for(i = 0; i < ntimes; i++){
    fortwrite(times + i, sizeof(float), 1, file);
    fortwrite(qdata + i*nframe, sizeof(float), nframe, file);
  }

  fclose(file);

  return;
}

/* ------------------ getplot3dq ------------------------ */

// to pass in the nx, ny, and nz values. This previously allowed us to allocate
// prior to this function.

void getplot3dq(const char *qfilename, int nx, int ny, int nz, float *qq, float *qmin, float *qmax,
                int *error, int isotest){
  float qval;

  if(qmin != NULL && qmax != NULL){
    int i;

    for(i = 0; i < 6; i++){
      qmin[i] = 0.0;
      qmax[i] = 1.0;
    }
  }
  uint32_t npts[3] = {0};
  if(isotest == 0){
    *error = 0;
    FILE *file = FOPEN(qfilename, "rb");
    if(file == NULL){
      fprintf(stderr, " The file name, %s does not exist\n", qfilename);
      exit(1);
    }
    *error = fortread(npts, sizeof(*npts), 3, file);
    if(*error) goto end;
    uint32_t nxpts = npts[0];
    uint32_t nypts = npts[1];
    uint32_t nzpts = npts[2];
    if(nx == nxpts && ny == nypts && nz == nzpts){
      float zeros[4];
      *error = fortread(zeros, sizeof(*zeros), 4, file);
      if(*error) goto end;
      *error = fortread(qq, sizeof(*qq), nxpts * nypts * nzpts * 5, file);
      if(*error) goto end;
    } else{
      *error = 1;
      fprintf(stderr, " *** Fatal error in getplot3dq ***\n");
      fprintf(stderr, " Grid size found in plot3d file was: %d,%d,%d\n", (int)nxpts, (int)nypts, (int)nzpts);
      fprintf(stderr, " Was expecting: %d,%d,%d\n", nx, ny, nz);
      exit(1);
    }
  end:
    fclose(file);
  }
  else{
    int i;
    for(i = 0; i < nx; i++){

      int j;
      for(j = 0; j < ny; j++){

        int k;
        for(k = 0; k < nz; k++){
          qval = pow(i - nx / 2, 2) + pow(j - ny / 2, 2) + pow(k - nz / 2, 2);
          qval = sqrt(qval);
          if(isotest == 1){
            qq[i * nx * ny * nz + j * ny * nz + k * nz + 1] = 0.0;
            qq[i * nx * ny * nz + j * ny * nz + k * nz + 2] = 0.0;
            qq[i * nx * ny * nz + j * ny * nz + k * nz + 3] = qval;
            qq[i * nx * ny * nz + j * ny * nz + k * nz + 4] = qval;
            qq[i * nx * ny * nz + j * ny * nz + k * nz + 5] = qval;
          }
          if(isotest == 2){
            qq[i * nx * ny * nz + j * ny * nz + k * nz + 1] = qval;
            qq[i * nx * ny * nz + j * ny * nz + k * nz + 2] = 1.1 * qval;
            qq[i * nx * ny * nz + j * ny * nz + k * nz + 3] = 1.1 * qval;
            qq[i * nx * ny * nz + j * ny * nz + k * nz + 4] = 1.1 * qval;
            qq[i * nx * ny * nz + j * ny * nz + k * nz + 5] = 1.1 * qval;
          }
        }
      }
    }
    *error = 0;
  }
  if(qmin != NULL && qmax != NULL){
    int i, j;

    for(i = 0; i < 5; i++){
      float *qqq;

      qqq = qq + i*nx*ny*nz;
      qmin[i] = qqq[0];
      qmax[i] = qqq[0];
      for(j = 1; j < nx * ny * nz; j++){
        if(qqq[j] < qmin[i])qmin[i] = qqq[j];
        if(qqq[j] > qmax[i])qmax[i] = qqq[j];
      }
    }
    float *u, *v, *w;
    // assume u, v, w components of velocity are 2nd, 3rd and 4th variables in the plot3d file
    u = qq + nx*ny*nz;
    v = qq + 2*nx*ny*nz;
    w = qq + 3*nx*ny*nz;
    qmin[5] = sqrt(u[0] * u[0] + v[0] * v[0] + w[0] * w[0]);
    qmax[5] = qmin[5];
    for(j = 1; j < nx*ny*nz; j++){
      float speed;

      speed = sqrt(u[j]*u[j] + v[j]*v[j] + w[j]*w[j]);
      if(speed < qmin[5])qmin[5] = speed;
      if(speed > qmax[5])qmax[5] = speed;
    }
  }
}
