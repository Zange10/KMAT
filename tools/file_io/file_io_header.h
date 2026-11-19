#ifndef KMAT_FILE_IO_HEADER_H
#define KMAT_FILE_IO_HEADER_H

#include <stdbool.h>
#include <stdio.h>

enum FileType {BIN_FILE_TYPE_ITIN, BIN_FILE_TYPE_ITINS};

typedef struct ItinFileHeaderData {
	int file_type;
	int file_version, initial_file_version;
	int num_nodes, num_deps, num_itins;
	bool valid;
} ItinFileHeaderData;


bool store_header_in_bfile(FILE *file, ItinFileHeaderData header_data, int header_version);
ItinFileHeaderData load_header_from_bfile(FILE *file, bool is_single_itin);

#endif //KMAT_FILE_IO_HEADER_H
