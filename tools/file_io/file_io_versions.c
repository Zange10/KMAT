#include "file_io_versions.h"

BinVersions all_itins_file_versions[] = {
	{6, 4, 3, 5, 3, 3},
	{5, 3, 2, 4, 2, 2},
	{4, 3, 1, 3, 2, 2},
	{3, 3, 1, 2, 2, 2},
	{2, 2, 0, 2, 2, 2},
	{1, 0, 0, 3, 2, 0},
	{0, 0, 0, 2, 2, 0}
};
const int num_all_itins_file_versions = 7;
const BinVersions *current_itins_file_versions = &(all_itins_file_versions[0]);

int get_current_bin_file_version() {
	return current_itins_file_versions->file_version;
}

BinVersions get_itins_file_bin_versions_from_file_version(int file_version) {
	for(int i = 0; i < num_all_itins_file_versions; i++) {
		if(file_version == all_itins_file_versions[i].file_version) return all_itins_file_versions[i];
	}
	return (BinVersions) {-1};
}