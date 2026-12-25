#include "trajectory_optimizer.h"

#include "orbitlib_celestial.h"
#include "gui/gui_tools/coordinate_system.h"
#include "tools/celestial_systems.h"
#include "tools/tool_funcs.h"
#include "nbody_calculator/dynamics.h"
#include "nbody_calculator/post_sim_prop.h"
#include "numericslib.h"
#include "gui/settings.h"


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

	double jd0 = convert_date_JD((Datetime) {.y = 1951, .m = 3, .d = 21});
	double dt = 10.0*100*86400;
	int num_sysprops = 0;
	SystemPropagation sysprop[16];
	DataArray2 **ephem_err[16];
	int num_all_bodies = 0;

	sysprop[num_sysprops] = init_system_propagation(system, NULL);
	ephem_err[num_sysprops] = malloc(sysprop[num_sysprops].num_bodies*2*sizeof(DataArray2*));
	for(int i = 0; i < sysprop[num_sysprops].num_bodies*2; i++) ephem_err[num_sysprops][i] = data_array2_create();
	run_system_propagation(&sysprop[num_sysprops], jd0, dt, 1e-6, 1e-9, get_settings_datetime_system(), ephem_err[num_sysprops]);
	num_all_bodies += sysprop[num_sysprops].num_bodies;
	num_sysprops++;

	for(int c = 0; c < system->num_bodies; c++) {
		if(system->bodies[c]->system) {
			CelestSystem *subsystem = system->bodies[c]->system;

			sysprop[num_sysprops] = init_system_propagation(subsystem, &sysprop[0]);
			ephem_err[num_sysprops] = malloc(sysprop[num_sysprops].num_bodies*2*sizeof(DataArray2*));
			for(int i = 0; i < sysprop[num_sysprops].num_bodies*2; i++) ephem_err[num_sysprops][i] = data_array2_create();
			run_system_propagation(&sysprop[num_sysprops], jd0, dt, 1e-6, 1e-9, get_settings_datetime_system(), ephem_err[num_sysprops]);
			num_all_bodies += sysprop[num_sysprops].num_bodies;
			num_sysprops++;
		}
	}

	DataArray2 *pos[64];
	DataArray2 *energy[64];
	int temp_idx0 = 0;
	for(int c = 0; c < num_sysprops; c++) {
		for(int i = 0; i < sysprop[c].num_bodies; i++) pos[temp_idx0+i] = data_array2_create();
		for(int i = 0; i < sysprop[c].num_bodies; i++) energy[temp_idx0+i] = data_array2_create();
		temp_idx0 += sysprop[c].num_bodies;
	}

	int num = 10000;
	DataArray1 *test_t = data_array1_create();
	for(int n = 0; n < num; n++) {
		double max_time = data_array1_get(sysprop[0].t, -1);
		double time = n * max_time/(num-1);
		data_array1_append_new(test_t, time);
	}

	int cb_body_idx = -1;
	int body_idx0 = 0;
	for(int c = 0; c < num_sysprops; c++) {
		SystemPropagation sp = sysprop[c];
		if(c > 0) cb_body_idx = get_cb_sysprop_body_idx(&sysprop[0], sp.system->cb);
		Vector3 *curr_pos = malloc(sp.num_bodies*3*sizeof(Vector3));
		Vector3 *curr_vel = malloc(sp.num_bodies*3*sizeof(Vector3));
		for(int n = 0; n < data_array1_size(test_t); n+=10) {
			double time = data_array1_get(test_t, n);
			state_at_time3(curr_pos, curr_vel, time, sp.t, sp.x, sp.dxdt, sp.num_bodies);
			Vector3 cb_pos = vec3(0,0,0);
			if(c != 0) {
				SystemPropagation csp = sysprop[0];
				Vector3 *cbs_pos = malloc(csp.num_bodies*3*sizeof(Vector3));
				Vector3 *cbs_vel = malloc(csp.num_bodies*3*sizeof(Vector3));
				state_at_time3(cbs_pos, cbs_vel, time, csp.t, csp.x, csp.dxdt, csp.num_bodies);
				cb_pos = cbs_pos[cb_body_idx];
				free(cbs_pos); free(cbs_vel);
			}

			for(int i = 0; i < sp.num_bodies; i++) {
				Vector3 r = curr_pos[i];
				Vector3 v = curr_vel[i];
				double e = mag_vec3(r) == 0 ? 0 : sq_mag_vec3(v)/2 - sp.all_bodies[0]->mu/mag_vec3(r);

				r = add_vec3(r, cb_pos);

				data_array2_append_new(pos[body_idx0+i], vec2(r.x, r.y));
				data_array2_append_new(energy[body_idx0+i], vec2(time/86400, e));
			}
		}
		body_idx0 += sp.num_bodies;
		free(curr_pos);
		free(curr_vel);
	}

	for(int i = 0; i < num_sysprops; i++) free_system_propagation(sysprop[i]);

	clear_coordinate_system(cs1);
	clear_coordinate_system(cs2);
	clear_coordinate_system(cs3);

	body_idx0 = 0;
	for(int c = 0; c < num_sysprops; c++) {
		SystemPropagation sp = sysprop[c];
		for(int i = 0; i < sp.num_bodies; i++) {
			plot_scatter_data2(cs0, pos[body_idx0+i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
			plot_scatter_data2(cs1, energy[body_idx0+i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
			plot_scatter_data2(cs2, ephem_err[c][i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
			plot_scatter_data2(cs3, ephem_err[c][sp.num_bodies+i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		}
		body_idx0 += sp.num_bodies;
	}
	for(int i = 0; i < num_sysprops; i++) free(ephem_err[i]);
}


void end_trajectory_optimizer() {

}