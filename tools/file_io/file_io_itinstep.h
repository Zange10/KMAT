#ifndef KMAT_FILE_IO_ITINSTEP_H
#define KMAT_FILE_IO_ITINSTEP_H

#include <stdio.h>
#include "orbitlib_celestial.h"
#include "orbit_calculator/itin_tool.h"

bool store_steps_in_bfile(FILE *file, struct ItinStep *step, CelestSystem *system, int step_version);
struct ItinStep * load_steps_from_bfile(FILE *file, CelestSystem *system, int step_version);

#endif //KMAT_FILE_IO_ITINSTEP_H
