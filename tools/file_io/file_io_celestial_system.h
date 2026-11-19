#ifndef KMAT_FILE_IO_CELESTIAL_SYSTEM_H
#define KMAT_FILE_IO_CELESTIAL_SYSTEM_H

#include "orbitlib_celestial.h"

#include <orbitlib_fileio.h>
#include <stdio.h>


union CelestialSystemBin convert_celestial_system_bin(CelestSystem *system, int system_bin_version);

CelestSystem * convert_bin_celestial_system(union CelestialSystemBin bin_system, int system_bin_version);

union CelestialBodyBin convert_celestial_body_bin(Body *body, CelestSystem *system, int body_bin_version);

Body * convert_bin_celestial_body(union CelestialBodyBin bin_body, CelestSystem *system, int body_bin_version);

bool store_celestial_system_in_bfile(FILE *file, CelestSystem *system, int system_version, int body_version);

CelestSystem * load_celestial_system_from_bfile(FILE *file, int system_version, int body_version);

#endif //KMAT_FILE_IO_CELESTIAL_SYSTEM_H
