#ifndef KMAT_FILE_IO_VERSIONS_H
#define KMAT_FILE_IO_VERSIONS_H

typedef struct BinVersions {
	int file_version, header_version, calcdata_version, body_version, system_version, itin_step_version;
} BinVersions;

int get_current_bin_file_version();
BinVersions get_itins_file_bin_versions_from_file_version(int file_version);
BinVersions get_itin_file_bin_versions_from_file_version(int file_version);

#endif //KMAT_FILE_IO_VERSIONS_H
