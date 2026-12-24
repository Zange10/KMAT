#include "trajectory_optimizer.h"

#include "orbitlib_celestial.h"
#include "gui/gui_tools/coordinate_system.h"
#include "tools/celestial_systems.h"
#include "tools/tool_funcs.h"
#include "nbody_calculator/dynamics.h"
#include "nbody_calculator/post_sim_prop.h"
#include "numericslib.h"


GObject *da_to_tl;
GObject *da_to_tr;
GObject *da_to_bl;
GObject *da_to_br;



CoordinateSystem *cs0;
CoordinateSystem *cs1;
CoordinateSystem *cs2;
CoordinateSystem *cs3;

void init_trajectory_optimizer(GtkBuilder *builder) {
	da_to_tl = gtk_builder_get_object(builder, "da_to_tl");
	da_to_tr = gtk_builder_get_object(builder, "da_to_tr");
	da_to_bl = gtk_builder_get_object(builder, "da_to_bl");
	da_to_br = gtk_builder_get_object(builder, "da_to_br");


	cs0 = new_coordinate_system(GTK_WIDGET(da_to_tl));
	cs1 = new_coordinate_system(GTK_WIDGET(da_to_tr));
	cs2 = new_coordinate_system(GTK_WIDGET(da_to_bl));
	cs3 = new_coordinate_system(GTK_WIDGET(da_to_br));
}

G_MODULE_EXPORT void on_to_calc() {
	CelestSystem *system = get_system_by_name("Solar System (Ephemeris)");
	// system = system->bodies[3]->system;
	Body *all_bodies[64];
	int min_ephem = 0;
	int max_ephem = 5;

	int num_bodies = system->num_bodies+1;
	all_bodies[0] = system->cb;
	for(int i = 0; i < system->num_bodies; i++) all_bodies[i+1] = system->bodies[i];

	double *x = calloc(num_bodies*6, sizeof(double));
	double *x_target = calloc(num_bodies*6, sizeof(double));
	create_state_space_from_system(system, min_ephem, x);

	for(int i = 0; i < num_bodies; i++) {
		Vector3 *r = (Vector3*) &x[i*3];
		Vector3 *v = (Vector3*) &x[(system->num_bodies+1)*3 + i*3];

		printf("%s\n", all_bodies[i]->name);
		print_vec3(scale_vec3(*r, 1e-9));
		print_vec3(scale_vec3(*v, 1e-3));
	}

	ModelParams params = {
		.num_bodies = num_bodies,
		.all_bodies = all_bodies,
		.r_acc = 1e-3,
		.v_acc = 1e-6
	};

	ODEParams ode = {
		.params = (void*) &params,
		.dxdt_func = &model_dxdt,
		.num_states = num_bodies*6,
		.acc_func = &model_error_acc
	};

	DataArray2 *pos[64];
	DataArray2 *pos2[64];
	DataArray2 *energy[64];
	DataArray2 *errors[64];
	for(int i = 0; i < num_bodies; i++) errors[i] = data_array2_create();
	for(int i = 0; i < num_bodies; i++) pos[i] = data_array2_create();
	for(int i = 0; i < num_bodies; i++) pos2[i] = data_array2_create();
	for(int i = 0; i < num_bodies; i++) energy[i] = data_array2_create();
	double t = 0;
	for(int i = 1; i < num_bodies; i++) data_array2_append_new(errors[i-1], vec2(0, 0));
	DataArray1 *all_t = data_array1_create();
	DataArrayN *all_x = data_arrayn_create(ode.num_states);
	DataArrayN *all_dxdt = data_arrayn_create(ode.num_states);

	double sim_time = 0;

	for(int ephem_idx = min_ephem+1; ephem_idx <= max_ephem; ephem_idx++) {
		printf("%d\n", ephem_idx);
		double dt_in_days = all_bodies[1]->ephem[ephem_idx].epoch-all_bodies[1]->ephem[ephem_idx-1].epoch;
		double total_prop_time = dt_in_days*86400;
		ODEResult res = run_dopri87_prop(x, t, ode, total_prop_time, true, true);
		reset_state_to_cb_in_origin(x, num_bodies);
		data_array1_append_array(all_t, res.t, true);
		data_arrayn_append_array(all_x, res.x, true);
		data_arrayn_append_array(all_dxdt, res.dxdt, true);
		res.t = NULL;
		res.x = NULL;
		res.dxdt = NULL;
		free_ode_result(res);
		sim_time += res.calc_time;
		t+=total_prop_time;

		create_state_space_from_system(system, ephem_idx, x_target);

		Vector3 *r = (Vector3*) x;
		Vector3 *r_t = (Vector3*) x_target;

		for(int i = 1; i < num_bodies; i++) {
			double err = mag_vec3(subtract_vec3(r[i], r_t[i]));
			printf("%f    %s\n", err*1e-3, all_bodies[i]->name);
			// data_array2_append_new(pos[i-1], vec2(r[i].x, r[i].y));
			data_array2_append_new(errors[i-1], vec2(t/86400, err*1e-3));
		}
	}

	reset_recorded_states_to_cb_in_origin(all_x, num_bodies);
	reset_recorded_states_to_cb_in_origin(all_dxdt, num_bodies);

	printf("\n\ntotal sim time: %fs\n", sim_time);

	free(x); free(x_target);



	DataArrayN *all_x_ = data_arrayn_create(num_bodies*6);
	DataArray1 *all_t_ = data_array1_create();
	for(int i = 0; i < data_arrayn_size(all_x); i += 2) {
		data_arrayn_append_new_from_values(all_x_, data_arrayn_get(all_x, i));
		data_array1_append_new(all_t_, data_array1_get(all_t, i));
	}


	// for(int n = 0; n < data_array1_size(all_t); n++) {
	// 	double time = data_array1_get(all_t, n);
	//
	// 	for(int i = 1; i < num_bodies; i++) {
	// 		Vector3 r_ = *(Vector3*) &data_arrayn_get(all_x, n)[i*3];
	// 		Vector3 v_ = *(Vector3*) &data_arrayn_get(all_x, n)[num_bodies*3+i*3];
	// 		double e = sq_mag_vec3(v_)/2 - all_bodies[0]->mu/mag_vec3(r_);
	// 		// data_array2_append_new(pos[i-1], vec2(r_.x, r_.y));
	// 		data_array2_append_new(pos[i-1], vec2(time/86400, r_.x));
	// 	}
	// }

	int num = 10000;
	DataArray1 *test_t = data_array1_create();
	for(int n = 0; n < num; n++) {
		double max_time = data_array1_get(all_t, -1);
		double time = n * max_time/(num-1);
		data_array1_append_new(test_t, time);
	}

	Vector3 *curr_pos = malloc(num_bodies*3*sizeof(Vector3));
	Vector3 *curr_vel = malloc(num_bodies*3*sizeof(Vector3));
	DataArray3 **act_pos = malloc(num_bodies*sizeof(DataArray3*));
	for(int i = 0; i < num_bodies; i++) act_pos[i] = data_array3_create();
	DataArray3 **test_pos1 = malloc(num_bodies*sizeof(DataArray3*));
	for(int i = 0; i < num_bodies; i++) test_pos1[i] = data_array3_create();
	DataArray3 **test_pos2 = malloc(num_bodies*sizeof(DataArray3*));
	for(int i = 0; i < num_bodies; i++) test_pos2[i] = data_array3_create();
	DataArray3 **test_pos3 = malloc(num_bodies*sizeof(DataArray3*));
	for(int i = 0; i < num_bodies; i++) test_pos3[i] = data_array3_create();
	DataArray2 *err1[64];
	for(int i = 0; i < num_bodies; i++) err1[i] = data_array2_create();
	DataArray2 *err2[64];
	for(int i = 0; i < num_bodies; i++) err2[i] = data_array2_create();
	DataArray2 *err3[64];
	for(int i = 0; i < num_bodies; i++) err3[i] = data_array2_create();
	TimingMeasurements tm = init_timing_measurements();

	double *x_ = calloc(num_bodies*6, sizeof(double));
	start_time_measurement(&tm);
	for(int n = 0; n < data_array1_size(test_t); n++) {
		double time = data_array1_get(test_t, n);
		int idx0 = get_interpolation_init_idx(time, all_t);
		x = data_arrayn_get(all_x, idx0);
		memcpy(x_, x, num_bodies*6*sizeof(double));
		run_dopri87_prop(x_, t, ode, time-data_array1_get(all_t, idx0), false, false);
		reset_state_to_cb_in_origin(x_, num_bodies);
		for(int i = 0; i < num_bodies; i++) {
			Vector3 r = *(Vector3*)&x[3*i];
			data_array3_append_new(act_pos[i], *(Vector3*)&x_[3*i]);
			// data_array2_append_new(pos[i], vec2(r.x, r.y));
		}
	}
	end_time_measurement(&tm, "Prop");
	free(x_);

	start_time_measurement(&tm);
	for(int n = 0; n < data_array1_size(test_t); n++) {
		double time = data_array1_get(test_t, n);
		positions_at_time2(curr_pos, time, all_x, all_t, num_bodies, all_bodies[0]->mu);
		for(int i = 0; i < num_bodies; i++) data_array3_append_new(test_pos1[i], curr_pos[i]);
	}
	end_time_measurement(&tm, "Hermite2");

	start_time_measurement(&tm);
	for(int n = 0; n < data_array1_size(test_t); n++) {
		double time = data_array1_get(test_t, n);
		positions_at_time(curr_pos, time, all_x, all_t, num_bodies);
		for(int i = 0; i < num_bodies; i++) data_array3_append_new(test_pos2[i], curr_pos[i]);
	}
	end_time_measurement(&tm, "Hermite1");

	start_time_measurement(&tm);
	for(int n = 0; n < data_array1_size(test_t); n++) {
		double time = data_array1_get(test_t, n);
		positions_at_time3(curr_pos, time, all_t, all_x, all_dxdt, num_bodies);
		for(int i = 0; i < num_bodies; i++) data_array3_append_new(test_pos3[i], curr_pos[i]);
	}
	end_time_measurement(&tm, "Hermite3");
	print_timing_measurements(tm);
	free_timing_measurements(&tm);

	for(int n = 0; n < data_array1_size(test_t); n++) {
		double time = data_array1_get(test_t, n);
		for(int i = 0; i < num_bodies; i++) {
			double err1_mag = mag_vec3(subtract_vec3(data_array3_get(test_pos1[i], n), data_array3_get(act_pos[i], n)));
			double err2_mag = mag_vec3(subtract_vec3(data_array3_get(test_pos2[i], n), data_array3_get(act_pos[i], n)));
			double err3_mag = mag_vec3(subtract_vec3(data_array3_get(test_pos3[i], n), data_array3_get(act_pos[i], n)));
			data_array2_append_new(err1[i], vec2(time/86400, err1_mag));
			data_array2_append_new(err2[i], vec2(time/86400, err2_mag));
			data_array2_append_new(err3[i], vec2(time/86400, err3_mag));
		}
	}

	// Vector3 *curr_pos = malloc(num_bodies*3*sizeof(Vector3));
	// Vector3 *curr_vel = malloc(num_bodies*3*sizeof(Vector3));
	// for(int n = 0; n < data_array1_size(all_t); n+=10) {
	// 	double time = data_array1_get(all_t, n);
	//
	// 	// state_at_time(curr_pos, curr_vel, time, all_x_, all_t_, num_bodies);
	// 	// positions_at_time2(curr_pos, time, all_x_, all_t_, num_bodies, all_bodies[0]->mu);
	//
	// 	int idx0 = n-1; if(idx0 < 0) idx0 = 0;
	// 	x = data_arrayn_get(all_x, idx0);
	// 	double *x_ = calloc(num_bodies*6, sizeof(double));
	// 	memcpy(x_, x, num_bodies*6*sizeof(double));
	// 	run_dopri87_prop(x_, t, ode, time-data_array1_get(all_t, idx0), false);
	// 	reset_state_to_cb_in_origin(x_, num_bodies);
	// 	for(int i = 1; i < num_bodies; i++) curr_pos[i] = *(Vector3*)&x_[3*i];
	// 	free(x_);
	//
	// 	for(int i = 1; i < num_bodies; i++) {
	// 		Vector3 r = curr_pos[i];
	// 		// Vector3 v = curr_vel[i];
	//
	// 		Vector3 r_ = *(Vector3*) &data_arrayn_get(all_x, n)[i*3];
	// 		Vector3 v_ = *(Vector3*) &data_arrayn_get(all_x, n)[num_bodies*3+i*3];
	// 		double r_err = mag_vec3(subtract_vec3(r, r_));
	// 		// double v_err = mag_vec3(subtract_vec3(v, v_));
	// 		// data_array2_append_new(pos[i-1], vec2(r_.x, r_.y));
	// 		data_array2_append_new(pos[i-1], vec2(time/86400, r_err));
	//
	// 		// double e = sq_mag_vec3(v)/2 - all_bodies[0]->mu/mag_vec3(r);
	//
	// 		data_array2_append_new(pos2[i-1], vec2(r.x, r.y));
	// 		// data_array2_append_new(energy[i-1], vec2(time/86400, e));
	// 	}
	// }

	data_array1_free(all_t);
	data_arrayn_free(all_x);
	data_arrayn_free(all_dxdt);
	free(curr_pos);
	free(curr_vel);

	clear_coordinate_system(cs1);
	clear_coordinate_system(cs2);
	clear_coordinate_system(cs3);
	for(int i = 0; i < num_bodies; i++) {
		// plot_scatter_data2(cs1, energy[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		// plot_scatter_data2(cs3, errors[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		// plot_scatter_data2(cs2, pos2[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		plot_scatter_data2(cs2, pos[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		plot_scatter_data2(cs0, err1[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		plot_scatter_data2(cs1, err2[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		plot_scatter_data2(cs3, err3[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	}
}


void end_trajectory_optimizer() {

}