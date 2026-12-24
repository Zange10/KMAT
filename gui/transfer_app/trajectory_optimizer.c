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
	system = system->bodies[7]->system;

	double jd0 = convert_date_JD((Datetime) {.y = 1951, .m = 3, .d = 21});
	double dt = 10.0*365*86400;

	SystemPropagation sysprop = init_system_propagation(system);
	DataArray2 **ephem_err = malloc(sysprop.num_bodies*2*sizeof(DataArray2*));
	for(int i = 0; i < sysprop.num_bodies*2; i++) ephem_err[i] = data_array2_create();
	run_system_propagation(sysprop, jd0, dt, 1e-6, 1e-9, get_settings_datetime_system(), ephem_err);

	DataArray2 *pos[64];
	DataArray2 *energy[64];
	for(int i = 0; i < sysprop.num_bodies; i++) pos[i] = data_array2_create();
	for(int i = 0; i < sysprop.num_bodies; i++) energy[i] = data_array2_create();

	int num = 100000;
	DataArray1 *test_t = data_array1_create();
	for(int n = 0; n < num; n++) {
		double max_time = data_array1_get(sysprop.t, -1);
		double time = n * max_time/(num-1);
		data_array1_append_new(test_t, time);
	}

	Vector3 *curr_pos = malloc(sysprop.num_bodies*3*sizeof(Vector3));
	Vector3 *curr_vel = malloc(sysprop.num_bodies*3*sizeof(Vector3));
	for(int n = 0; n < data_array1_size(test_t); n+=10) {
		double time = data_array1_get(test_t, n);
		state_at_time3(curr_pos, curr_vel, time, sysprop.t, sysprop.x, sysprop.dxdt, sysprop.num_bodies);

		for(int i = 0; i < sysprop.num_bodies; i++) {
			Vector3 r = curr_pos[i];
			Vector3 v = curr_vel[i];

			double e = mag_vec3(r) == 0 ? 0 : sq_mag_vec3(v)/2 - sysprop.all_bodies[0]->mu/mag_vec3(r);

			data_array2_append_new(pos[i], vec2(r.x, r.y));
			data_array2_append_new(energy[i], vec2(time/86400, e));
		}
	}

	free_system_propagation(sysprop);

	clear_coordinate_system(cs1);
	clear_coordinate_system(cs2);
	clear_coordinate_system(cs3);
	for(int i = 0; i < sysprop.num_bodies; i++) {
		plot_scatter_data2(cs0, pos[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		plot_scatter_data2(cs1, energy[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		plot_scatter_data2(cs2, ephem_err[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
		plot_scatter_data2(cs3, ephem_err[sysprop.num_bodies+i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	}
	free(ephem_err);
}


void end_trajectory_optimizer() {

}