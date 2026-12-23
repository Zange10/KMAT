#ifndef KMAT_POST_SIM_PROP_H
#define KMAT_POST_SIM_PROP_H

#include "numericslib.h"

void positions_at_time(Vector3 *pos, double t, DataArrayN *all_x, DataArray1 *all_t, int num_bodies);

#endif //KMAT_POST_SIM_PROP_H