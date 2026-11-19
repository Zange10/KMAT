#include "file_io_readwrite.h"

#include <stdint.h>

void write_u8(FILE *file, int value) {
	uint8_t value_uint8_t = (uint8_t) value;
	fwrite(&value_uint8_t, sizeof(uint8_t), 1, file);
}

void write_u16(FILE *file, int value) {
	uint16_t value_uint16_t = (uint16_t) value;
	fwrite(&value_uint16_t, sizeof(uint16_t), 1, file);
}

void write_u32(FILE *file, int value) {
	uint32_t value_uint32_t = (uint32_t) value;
	fwrite(&value_uint32_t, sizeof(uint32_t), 1, file);
}

void write_i32(FILE *file, int value) {
	int32_t value_uint32_t = (int32_t) value;
	fwrite(&value_uint32_t, sizeof(int32_t), 1, file);
}

void write_dbl(FILE *file, double value) {
	fwrite(&value, sizeof(double), 1, file);
}

void write_vec3(FILE *file, Vector3 vec) {
	write_dbl(file, vec.x);
	write_dbl(file, vec.y);
	write_dbl(file, vec.z);
}

void write_str(FILE *file, char *str, int length) {
	fwrite(str, sizeof(char), length, file);
}

void read_u8(FILE *file, int *value) {
	uint8_t value_uint8_t;
	fread(&value_uint8_t, sizeof(uint8_t), 1, file);
	*value = (int) value_uint8_t;
}

void read_u16(FILE *file, int *value) {
	uint16_t value_uint16_t;
	fread(&value_uint16_t, sizeof(uint16_t), 1, file);
	*value = (int) value_uint16_t;
}

void read_u32(FILE *file, int *value) {
	uint32_t value_uint32_t;
	fread(&value_uint32_t, sizeof(uint32_t), 1, file);
	*value = (int) value_uint32_t;
}

void read_i32(FILE *file, int *value) {
	int32_t value_int32_t;
	fread(&value_int32_t, sizeof(int32_t), 1, file);
	*value = (int) value_int32_t;
}

void read_dbl(FILE *file, double *value) {
	fread(&value, sizeof(double), 1, file);
}

void read_vec3(FILE *file, Vector3 *vec) {
	read_dbl(file, &vec->x);
	read_dbl(file, &vec->y);
	read_dbl(file, &vec->z);
}

void read_str(FILE *file, char *str, int length) {
	fread(str, sizeof(char), length, file);
}