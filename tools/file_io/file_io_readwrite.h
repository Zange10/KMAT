#ifndef KMAT_FILE_IO_READWRITE_H
#define KMAT_FILE_IO_READWRITE_H

#include <stdio.h>
#include "geometrylib_vec.h"

void write_u8(FILE *file, int value);
void write_u16(FILE *file, int value);
void write_u32(FILE *file, int value);
void write_i32(FILE *file, int value);
void write_dbl(FILE *file, double value);
void write_vec3(FILE *file, Vector3 vec);
void write_str(FILE *file, char *str, int length);

void read_u8(FILE *file, int *value);
void read_u16(FILE *file, int *value);
void read_u32(FILE *file, int *value);
void read_i32(FILE *file, int *value);
void read_dbl(FILE *file, double *value);
void read_vec3(FILE *file, Vector3 *vec);
void read_str(FILE *file, char *str, int length);

#endif //KMAT_FILE_IO_READWRITE_H
