#include "post_sim_prop.h"
#include "dynamics.h"


Vector3 position_from_hermite(Vector3 r0, Vector3 r1, Vector3 v0, Vector3 v1, double x, double h) {
	if(h == 0 || x == 0) return r0;
	if(x == h) return r1;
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

Vector3 velocity_from_hermite(Vector3 r0, Vector3 r1, Vector3 v0, Vector3 v1, double x, double h) {
	if(h == 0 || x == 0) return v0;
	if(x == h) return v1;
	double t = x/h;
	double t2 = t*t;
	double h00 = 6*t2 - 6*t;
	double h10 = 3*t2 - 4*t + 1;
	double h01 = -6*t2 + 6*t;
	double h11 = 3*t2-2*t;

	return vec3(
		h00/h*r0.x + h10*v0.x + h01/h*r1.x + h11*v1.x,
		h00/h*r0.y + h10*v0.y + h01/h*r1.y + h11*v1.y,
		h00/h*r0.z + h10*v0.z + h01/h*r1.z + h11*v1.z
		);
}

Vector3 position_from_quintic_hermite(Vector3 r0, Vector3 r1, Vector3 v0, Vector3 v1, Vector3 a0, Vector3 a1, double x, double h) {
	if(h == 0 || x == 0) return r0;
	if(x == h) return r1;
	double t = x/h;
	double t2 = t*t;
	double t3 = t2*t;
	double t4 = t3 * t;
	double t5 = t4 * t;

	// Position basis functions
	double h00 = 1.0 - 10.0*t3 + 15.0*t4 - 6.0*t5;
	double h01 = 10.0*t3 - 15.0*t4 + 6.0*t5;

	// Velocity basis functions
	double h10 = t - 6.0*t3 + 8.0*t4 - 3.0*t5;
	double h11 = -4.0*t3 + 7.0*t4 - 3.0*t5;

	// Acceleration basis functions
	double h20 = 0.5*t2 - 1.5*t3 + 1.5*t4 - 0.5*t5;
	double h21 = 0.5*t3 - t4 + 0.5*t5;

	return vec3(
		h00*r0.x + h01*r1.x + h10*h*v0.x + h11*h*v1.x + h20*h*h*a0.x + h21*h*h*a1.x,
		h00*r0.y + h01*r1.y + h10*h*v0.y + h11*h*v1.y + h20*h*h*a0.y + h21*h*h*a1.y,
		h00*r0.z + h01*r1.z + h10*h*v0.z + h11*h*v1.z + h20*h*h*a0.z + h21*h*h*a1.z
	);
}

Vector3 velocity_from_quintic_hermite(Vector3 r0, Vector3 r1, Vector3 v0, Vector3 v1, Vector3 a0, Vector3 a1, double x, double h) {
	if(h == 0 || x == 0) return v0;
	if(x == h) return v1;
	double t = x/h;
	double t2 = t*t;
	double t3 = t2*t;
	double t4 = t3 * t;

	// Position basis functions
	double h00 = -30.0*t2 + 60.0*t3 - 30.0*t4;
	double h01 = 30.0*t2 - 60.0*t3 + 30.0*t4;

	// Velocity basis functions
	double h10 = 1 - 18.0*t2 + 32.0*t3 - 15.0*t4;
	double h11 = -12.0*t2 + 28.0*t3 - 15.0*t4;

	// Acceleration basis functions
	double h20 = t - 4.5*t2 + 6.0*t3 - 2.5*t4;
	double h21 = 1.5*t2 - 4.0*t3 + 2.5*t4;

	return vec3(
		h00/h*r0.x + h01/h*r1.x + h10*v0.x + h11*v1.x + h20*h*a0.x + h21*h*a1.x,
		h00/h*r0.y + h01/h*r1.y + h10*v0.y + h11*v1.y + h20*h*a0.y + h21*h*a1.y,
		h00/h*r0.z + h01/h*r1.z + h10*v0.z + h11*v1.z + h20*h*a0.z + h21*h*a1.z
	);
}

int get_interpolation_init_idx(double t, DataArray1 *all_t) {
	if(t <= data_array1_get(all_t, 1)) return 0;
	size_t num = data_array1_size(all_t);
	if(t >= data_array1_get(all_t, (int) num-2)) return num-2;

	int idx0 = 0, idx1 = (int) num - 1;
	double *t_data = data_array1_get_data(all_t);

	while(idx0 < idx1-1) {
		int idx_m = (idx0 + idx1)/2;
		if(t_data[idx_m] <= t && t_data[idx_m+1] > t) {
			idx0 = idx_m; break;
		}

		if(t_data[idx_m] < t) idx0 = idx_m;
		else idx1 = idx_m;
	}

	return idx0;
}

void positions_at_time(Vector3 *pos, double t, DataArrayN *all_x, DataArray1 *all_t, int num_bodies) {
	int idx0 = get_interpolation_init_idx(t, all_t);
	int idx1 = idx0+1;
	double *t_data = data_array1_get_data(all_t);
	double h = t_data[idx1] - t_data[idx0];

	for(int i = 0; i < num_bodies; i++) {
		Vector3 r0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[i*3]);
		Vector3 r1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[i*3]);
		Vector3 v0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[num_bodies*3 + i*3]);
		Vector3 v1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[num_bodies*3 + i*3]);

		pos[i] = position_from_hermite(r0, r1, v0, v1, t-t_data[idx0], h);
	}
}

void positions_at_time2(Vector3 *pos, double t, DataArrayN *all_x, DataArray1 *all_t, int num_bodies, double mu) {
	int idx0 = get_interpolation_init_idx(t, all_t);
	int idx1 = idx0+1;
	double *t_data = data_array1_get_data(all_t);
	double h = t_data[idx1] - t_data[idx0];

	for(int i = 0; i < num_bodies; i++) {
		Vector3 r0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[i*3]);
		Vector3 r1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[i*3]);
		Vector3 v0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[num_bodies*3 + i*3]);
		Vector3 v1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[num_bodies*3 + i*3]);


		double sq_r0_mag = sq_mag_vec3(r0);
		double sq_r1_mag = sq_mag_vec3(r1);
		if(sq_r0_mag == 0) {pos[i] = r0; continue;}
		if(sq_r1_mag == 0) {pos[i] = r1; continue;}

		Vector3 r0_norm = norm_vec3(r0);
		Vector3 r1_norm = norm_vec3(r1);
		Vector3 a0 = scale_vec3(r0_norm, -mu/sq_r0_mag);
		Vector3 a1 = scale_vec3(r1_norm, -mu/sq_r1_mag);

		pos[i] = position_from_quintic_hermite(r0, r1, v0, v1, a0, a1, t-t_data[idx0], h);
	}
}

void positions_at_time3(Vector3 *pos, double t, DataArray1 *all_t, DataArrayN *all_x, DataArrayN *all_dxdt, int num_bodies) {
	int idx0 = get_interpolation_init_idx(t, all_t);
	int idx1 = idx0+1;
	double *t_data = data_array1_get_data(all_t);
	double h = t_data[idx1] - t_data[idx0];

	for(int i = 0; i < num_bodies; i++) {
		Vector3 r0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[i*3]);
		Vector3 r1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[i*3]);
		Vector3 v0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[num_bodies*3 + i*3]);
		Vector3 v1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[num_bodies*3 + i*3]);
		Vector3 a0 = *((Vector3*) &data_arrayn_get(all_dxdt, idx0)[num_bodies*3 + i*3]);
		Vector3 a1 = *((Vector3*) &data_arrayn_get(all_dxdt, idx1)[num_bodies*3 + i*3]);

		pos[i] = position_from_quintic_hermite(r0, r1, v0, v1, a0, a1, t-t_data[idx0], h);
	}
}

void state_at_time(Vector3 *pos, Vector3 *vel, double t, DataArrayN *all_x, DataArray1 *all_t, int num_bodies) {
	int idx0 = get_interpolation_init_idx(t, all_t);
	int idx1 = idx0+1;
	double *t_data = data_array1_get_data(all_t);

	double h = t_data[idx1] - t_data[idx0];

	for(int i = 0; i < num_bodies; i++) {
		Vector3 r0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[i*3]);
		Vector3 r1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[i*3]);
		Vector3 v0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[num_bodies*3 + i*3]);
		Vector3 v1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[num_bodies*3 + i*3]);

		pos[i] = position_from_hermite(r0, r1, v0, v1, t-t_data[idx0], h);
		vel[i] = velocity_from_hermite(r0, r1, v0, v1, t-t_data[idx0], h);
	}
}

void state_at_time3(Vector3 *pos, Vector3 *vel, double t, DataArray1 *all_t, DataArrayN *all_x, DataArrayN *all_dxdt, int num_bodies) {
	int idx0 = get_interpolation_init_idx(t, all_t);
	int idx1 = idx0+1;
	double *t_data = data_array1_get_data(all_t);

	double h = t_data[idx1] - t_data[idx0];

	for(int i = 0; i < num_bodies; i++) {
		Vector3 r0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[i*3]);
		Vector3 r1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[i*3]);
		Vector3 v0 = *((Vector3*) &data_arrayn_get(all_x, idx0)[num_bodies*3 + i*3]);
		Vector3 v1 = *((Vector3*) &data_arrayn_get(all_x, idx1)[num_bodies*3 + i*3]);
		Vector3 a0 = *((Vector3*) &data_arrayn_get(all_dxdt, idx0)[num_bodies*3 + i*3]);
		Vector3 a1 = *((Vector3*) &data_arrayn_get(all_dxdt, idx1)[num_bodies*3 + i*3]);

		pos[i] = position_from_quintic_hermite(r0, r1, v0, v1, a0, a1, t-t_data[idx0], h);
		vel[i] = velocity_from_quintic_hermite(r0, r1, v0, v1, a0, a1, t-t_data[idx0], h);
	}
}

void reset_recorded_states_to_cb_in_origin(DataArrayN *all_x, int num_bodies) {
	for(int i = 0; i < data_arrayn_size(all_x); i++) {
		reset_state_to_cb_in_origin(data_arrayn_get(all_x, i), num_bodies);
	}
}