#ifndef KMAT_POST_SIM_PROP_H
#define KMAT_POST_SIM_PROP_H

#include "numericslib.h"

void positions_at_time(Vector3 *pos, double t, DataArrayN *all_x, DataArray1 *all_t, int num_bodies);
void positions_at_time2(Vector3 *pos, double t, DataArrayN *all_x, DataArray1 *all_t, int num_bodies, double mu);
void state_at_time(Vector3 *pos, Vector3 *vel, double t, DataArrayN *all_x, DataArray1 *all_t, int num_bodies);
void reset_recorded_states_to_cb_in_origin(DataArrayN *all_x, int num_bodies);

#endif //KMAT_POST_SIM_PROP_H