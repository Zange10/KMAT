#ifndef KMAT_FILE_IO_CALCDATA_H
#define KMAT_FILE_IO_CALCDATA_H

#include <stdbool.h>
#include <stdio.h>

#include "orbit_calculator/transfer_calc.h"


bool store_calcdata_in_bfile(FILE *file, Itin_Calc_Data calc_data, int calcdata_version);
Itin_Calc_Data load_calcdata_from_bfile(FILE *file, int calcdata_version, CelestSystem *system);
bool store_single_itin_seq_in_bfile(FILE *file, CelestSystem *system, struct ItinStep *step);
int * load_single_itin_seq_from_bfile(FILE *file, int num_nodes, int file_version);
ItinSequenceInfo load_seqinfo_from_old_bfile(FILE *file, CelestSystem *system);


#endif //KMAT_FILE_IO_CALCDATA_H
