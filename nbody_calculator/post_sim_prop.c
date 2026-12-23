#include "post_sim_prop.h"


Vector3 position_from_hermite(Vector3 r0, Vector3 r1, Vector3 v0, Vector3 v1, double x, double h) {
	if(h == 0) return r0;
	if(h == 1) return r1;
	double t = x/h;
	double t2 = t*t;
	double t3 = t2*t;
	double h00 = 2*t3 - 3*t2 + 1;
	double h10 = t3 - 2*t2 + t;
	double h01 = -2*t3 + 3*t2;
	double h11 = t3-t2;

	return vec3(
		h00*r0.x + h10*h*v0.x + h01*r1.x + h11*h*v1.x,
		h00*r0.y + h10*h*v0.y + h01*r1.y + h11*h*v1.y,
		h00*r0.z + h10*h*v0.z + h01*r1.z + h11*h*v1.z
		);
}

void positions_at_time(Vector3 *pos, double t, DataArrayN *all_x, DataArray1 *all_t, int num_bodies) {
	size_t num = data_array1_size(all_t);
	int idx0 = 0, idx1 = (int) num - 1;
	double *t_data = data_array1_get_data(all_t);

	if(t <= data_array1_get(all_t, 1)) {
		idx0 = 0; idx1 = 1;
	} else if(t >= data_array1_get(all_t, (int) num-2)) {
		idx0 = num-2; idx1 = num-1;
	} else {
		while(idx0 < idx1-1) {
			int idx_m = (idx0 + idx1)/2;
			if(t_data[idx_m] <= t && t_data[idx_m+1] > t) {
				idx0 = idx_m; break;
			}

			if(t_data[idx_m] < t) idx0 = idx_m;
			else idx1 = idx_m;
		}
	}

	double h = t_data[idx1] - t_data[idx0];

	for(int i = 0; i < num_bodies; i++) {
		Vector3 r0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[i*3]);
		Vector3 r1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[i*3]);
		Vector3 v0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[num_bodies*3 + i*3]);
		Vector3 v1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[num_bodies*3 + i*3]);

		pos[i] = position_from_hermite(r0, r1, v0, v1, t-t_data[idx0], h);
	}
}