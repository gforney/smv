#ifndef GETDATA_H_DEFINED
#define GETDATA_H_DEFINED
#include <stdio.h>

// TODO: remove this as a public-facing API when possible
int fortread(void *ptr, size_t size, size_t count, FILE *file);

void getzonesize(const char *zonefilename, int *nzonet, int *nrooms,
                 int *nfires, int *error);
FILE *openpart(const char *partfilename, int *error);
void closefortranfile(FILE *unit);
void getpartheader1(FILE *file, int *nclasses, int *fdsversion, int *size);
void getpartheader2(FILE *file, int nclasses, int *nquantities, int *size);
void getpartdataframe(FILE *file, int nclasses, int *nquantities, int *npoints,
                      float *time, int *tagdata, float *pdata, int *size,
                      int *error);
void getzonedata(const char *zonefilename, int *nzonet, int *nrooms,
                 int *nfires, float *zonet, float *zoneqfire, float *zonepr,
                 float *zoneylay, float *zonetl, float *zonetu, int *error);
void GetSliceFileDirection(int is1, int *is2ptr, int *iis1ptr, int *iis2ptr, int js1,
                           int *js2ptr, int ks1, int *ks2ptr, int *idirptr, int *joffptr,
                           int *koffptr, int *volsliceptr);
void writeslicedata(const char *slicefilename, int is1, int is2, int js1,
                    int js2, int ks1, int ks2, float *qdata, float *times,
                    int ntimes, int redirect_flag);
void getplot3dq(const char *qfilename, int nx, int ny, int nz, float *qq, float *qmin, float *qmax,
                int *error, int isotest);
// Translate character string of a color name to RGB value
void color2rgb(int rgb[3], const char *color);
#endif
