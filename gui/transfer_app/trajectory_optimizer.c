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
	DataArray2 *errors[64];
	for(int i = 0; i < num_bodies; i++) errors[i] = data_array2_create();
	for(int i = 0; i < num_bodies; i++) pos[i] = data_array2_create();
	for(int i = 0; i < num_bodies; i++) pos2[i] = data_array2_create();
	double t = 0;
	for(int i = 1; i < num_bodies; i++) data_array2_append_new(errors[i-1], vec2(0, 0));
	DataArray1 *all_t = data_array1_create();
	DataArrayN *all_x = data_arrayn_create(ode.num_states);

	double sim_time = 0;

	for(int ephem_idx = min_ephem+1; ephem_idx <= max_ephem; ephem_idx++) {
		printf("%d\n", ephem_idx);
		double dt_in_days = all_bodies[1]->ephem[ephem_idx].epoch-all_bodies[1]->ephem[ephem_idx-1].epoch;
		double total_prop_time = dt_in_days*86400;ODEResult res = run_dopri87_prop(x, t, ode, total_prop_time, true);
		data_array1_append_array(all_t, res.t, true);
		data_arrayn_append_array(all_x, res.x, true);
		res.t = NULL;
		res.x = NULL;
		free_ode_result(res);
		sim_time += res.calc_time;
		Vector3 r0 = *((Vector3*) x);
		for(int i = 0; i < num_bodies; i++) {
			Vector3 *r = (Vector3*) &x[i*3];
			*r = subtract_vec3(*r, r0);
		}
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

	printf("\n\ntotal sim time: %fs\n", sim_time);

	free(x); free(x_target);

	for(int n = 0; n < data_array1_size(all_t); n++) {
		double time = data_array1_get(all_t, n);

		for(int i = 1; i < num_bodies; i++) {
			Vector3 r_ = *(Vector3*) &data_arrayn_get(all_x, n)[i*3];
			data_array2_append_new(pos[i-1], vec2(r_.x, r_.y));
		}
	}

	int num = 2573;
	Vector3 *curr_pos = malloc(num_bodies*3*sizeof(Vector3));
	for(int n = 0; n < num; n++) {
		double max_time = data_array1_get(all_t, -1);
		double time = n * max_time/(num-1);

		positions_at_time(curr_pos, time, all_x, all_t, num_bodies);

		for(int i = 1; i < num_bodies; i++) {
			Vector3 r = curr_pos[i];
			data_array2_append_new(pos2[i-1], vec2(r.x, r.y));
		}
	}

	data_array1_free(all_t);
	data_arrayn_free(all_x);
	free(curr_pos);

	clear_coordinate_system(cs1);
	clear_coordinate_system(cs2);
	clear_coordinate_system(cs3);
	for(int i = 0; i < num_bodies; i++) {
		plot_scatter_data2(cs3, errors[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		scatter_data2(cs2, pos[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		plot_scatter_data2(cs0, pos2[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	}
}


void end_trajectory_optimizer() {

}