#include "itin_rework_test.h"
#include "ib_transfer_calc_tools.h"

#include "gui/gui_manager.h"
#include "gui/gui_tools/screen.h"
#include "gui/drawing.h"
#include "mesh.h"
#include "mesh_drawing.h"
#include "geometrylib.h"
#include "gui/gui_tools/coordinate_system.h"
#include "gui/itin_rework/ib_transfer_calc.h"
#include <math.h>
#include <sys/time.h>
#include "tools/tool_funcs.h"

#include "gui/gui_tools/coordinate_system_drawing.h"
#include "tools/tool_funcs.h"

GObject *ir_window;
GObject *da_ir_graphing0;
GObject *da_ir_graphing1;
GObject *cb_ir_system;
GObject *cb_ir_central_body;
GObject *cb_ir_depbody;
GObject *cb_ir_arrbody;
GObject *tf_ir_mindepdate;
GObject *tf_ir_maxdepdate;
GObject *tf_ir_mindur;
GObject *tf_ir_maxdur;
GObject *tf_ir_tolerance;
GObject *tf_ir_numdeps;
GObject *tf_ir_maxdv;
GObject *tf_ir_pcgroup0;
GObject *tf_ir_pcgroup1;
GObject *tf_ir_pcgroup2;

CelestSystem *ir_system;
CoordinateSystem *ir_coord_sys0;
CoordinateSystem *ir_coord_sys1;

Camera *cam0;
Camera *cam1;


double ir_dep_periapsis = 50e3;

void on_ir_screen_resize(GtkWidget *widget, cairo_t *cr, gpointer *ptr);
void update_ir_system_view();
void on_ir_screen_scroll(GtkWidget *widget, GdkEventScroll *event, gpointer *ptr);
void on_ir_screen_resize_cam(GtkWidget *widget, cairo_t *cr, gpointer *ptr);
void on_ir_screen_mouse_move(GtkWidget *widget, GdkEventButton *event, gpointer *ptr);


void init_itin_rework_test(GtkBuilder *builder) {
	ir_window = gtk_builder_get_object(builder, "window");
	da_ir_graphing0 = gtk_builder_get_object(builder, "da_ir_graphing0");
	da_ir_graphing1 = gtk_builder_get_object(builder, "da_ir_graphing1");
	cb_ir_system = gtk_builder_get_object(builder, "cb_ir_system");
	cb_ir_central_body = gtk_builder_get_object(builder, "cb_ir_central_body");
	cb_ir_depbody = gtk_builder_get_object(builder, "cb_ir_depbody");
	cb_ir_arrbody = gtk_builder_get_object(builder, "cb_ir_arrbody");
	tf_ir_mindepdate = gtk_builder_get_object(builder, "tf_ir_mindepdate");
	tf_ir_maxdepdate = gtk_builder_get_object(builder, "tf_ir_maxdepdate");
	tf_ir_mindur = gtk_builder_get_object(builder, "tf_ir_maxarrdate");
	tf_ir_maxdur = gtk_builder_get_object(builder, "tf_ir_maxdur");
	tf_ir_tolerance = gtk_builder_get_object(builder, "tf_ir_tolerance");
	tf_ir_numdeps = gtk_builder_get_object(builder, "tf_ir_numdeps");
	tf_ir_maxdv = gtk_builder_get_object(builder, "tf_ir_maxdv");
	tf_ir_pcgroup0 = gtk_builder_get_object(builder, "tf_ir_pcgroup0");
	tf_ir_pcgroup1 = gtk_builder_get_object(builder, "tf_ir_pcgroup1");
	tf_ir_pcgroup2 = gtk_builder_get_object(builder, "tf_ir_pcgroup2");

	ir_system = NULL;

	create_combobox_dropdown_text_renderer(cb_ir_system, GTK_ALIGN_CENTER);
	create_combobox_dropdown_text_renderer(cb_ir_central_body, GTK_ALIGN_CENTER);
	create_combobox_dropdown_text_renderer(cb_ir_depbody, GTK_ALIGN_CENTER);
	create_combobox_dropdown_text_renderer(cb_ir_arrbody, GTK_ALIGN_CENTER);
	update_system_dropdown(GTK_COMBO_BOX(cb_ir_system));
	if(get_num_available_systems() > 0) {
		ir_system = get_available_systems()[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_system))];
		update_central_body_dropdown(GTK_COMBO_BOX(cb_ir_central_body), ir_system);
		update_body_dropdown(GTK_COMBO_BOX(cb_ir_depbody), ir_system);
		update_body_dropdown(GTK_COMBO_BOX(cb_ir_arrbody), ir_system);
	}

	ir_coord_sys0 = new_coordinate_system(GTK_WIDGET(da_ir_graphing0));
	// ir_coord_sys1 = new_coordinate_system(GTK_WIDGET(da_ir_graphing1));

	// cam0 = new_camera(GTK_WIDGET(da_ir_graphing0), NULL, NULL, NULL, NULL, NULL);
	cam1 = new_camera(GTK_WIDGET(da_ir_graphing1),  &on_ir_screen_resize_cam, &on_enable_camera_rotation, &on_disable_camera_rotation, &on_ir_screen_mouse_move, &on_ir_screen_scroll);
	update_camera_to_celestial_system(cam1, ir_system, deg2rad(90), 0);

}

double global_t0 = 0, global_t1 = 0;
struct ItinStep step[1000];
int num_orbits = 0;

// TRANSFER PLANNER SYSTEM VIEW CALLBACKS -----------------------------------------------
void update_ir_system_view() {
	clear_camera_screen(cam1);
	if(ir_system == NULL) return;

	Body *body0 = get_body_by_name("Earth", ir_system);
	Body *body1 = get_body_by_name("Venus", ir_system);



	struct Orbit orbit = body1->orbit;
	if(ir_system->prop_method == EPHEMS) {
		struct OSV body_osv = osv_from_ephem(body1->ephem, body1->num_ephems, global_t1, ir_system->cb);
		orbit = constr_orbit_from_osv(body_osv.r, body_osv.v, ir_system->cb);
		// cam1->looking = norm_vec3(subtract_vec3(body_osv.r, cam1->pos));
	}
	draw_body(cam1, ir_system, body1, global_t1);
	draw_orbit(cam1, orbit);

	draw_body(cam1, ir_system, ir_system->cb, global_t0);

	draw_body(cam1, ir_system, body0, global_t0);
	orbit = body0->orbit;
	if(ir_system->prop_method == EPHEMS) {
		struct OSV body_osv = osv_from_ephem(body0->ephem, body0->num_ephems, global_t0, ir_system->cb);
		orbit = constr_orbit_from_osv(body_osv.r, body_osv.v, ir_system->cb);
	}
	draw_orbit(cam1, orbit);


	for(int i = 0; i < num_orbits; i++) {
		if(cross_vec3(step[i].r, step[i].v_dep).z > 0)
			cairo_set_source_rgb(cam1->screen->static_layer.cr, 0, 1.0, 1.0);
		else
			cairo_set_source_rgb(cam1->screen->static_layer.cr, 1.0, 1.0, 0.0);
		draw_trajectory(cam1, (OSV) {step[i].r, step[i].v_dep}, step[i].date, ir_system->cb);
	}

	draw_camera_image(cam1);
}

void on_ir_screen_scroll(GtkWidget *widget, GdkEventScroll *event, gpointer *ptr) {
	on_camera_zoom(widget, event, cam1);
	update_ir_system_view();
}

void on_ir_screen_resize_cam(GtkWidget *widget, cairo_t *cr, gpointer *ptr) {
	resize_camera_screen(cam1);
	update_ir_system_view();
}

void on_ir_screen_mouse_move(GtkWidget *widget, GdkEventButton *event, gpointer *ptr) {
	if (cam1->rotation_sensitive) {
		on_camera_rotate(cam1, event);
		update_ir_system_view();
	}
}



void remove_step_from_itinerary_void_ptr(void *ptr) { remove_step_from_itinerary(ptr); }

G_MODULE_EXPORT void on_ir_system_change() {
	if(get_num_available_systems() > 0) {
		ir_system = get_available_systems()[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_system))];
		update_central_body_dropdown(GTK_COMBO_BOX(cb_ir_central_body), ir_system);
		update_body_dropdown(GTK_COMBO_BOX(cb_ir_depbody), ir_system);
		update_body_dropdown(GTK_COMBO_BOX(cb_ir_arrbody), ir_system);
	}
}


G_MODULE_EXPORT void on_ir_central_body_change() {
	if(get_num_available_systems() > 0) {
		if(get_number_of_subsystems(get_available_systems()[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_system))]) == 0) {
			gtk_widget_set_sensitive(GTK_WIDGET(cb_ir_central_body), 0);
			return;
		}
		gtk_widget_set_sensitive(GTK_WIDGET(cb_ir_central_body), 1);
		CelestSystem *ic_og_system = get_available_systems()[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_system))];
		ir_system = get_subsystem_from_system_and_id(ic_og_system, gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_central_body)));
		update_body_dropdown(GTK_COMBO_BOX(cb_ir_depbody), ir_system);
		update_body_dropdown(GTK_COMBO_BOX(cb_ir_arrbody), ir_system);
	}
}

double * step_to_array(struct ItinStep *step) {
	double *array = malloc(NUM_PORKCHOP_MESH_VALUE_TYPES * sizeof(double));
	array[MESH_VAL_ARRDATE] = step->date;
	array[MESH_VAL_DEPX] = step->v_dep.x;
	array[MESH_VAL_DEPY] = step->v_dep.y;
	array[MESH_VAL_DEPZ] = step->v_dep.z;
	array[MESH_VAL_BODY_RX] = step->r.x;
	array[MESH_VAL_BODY_RY] = step->r.y;
	array[MESH_VAL_BODY_RZ] = step->r.z;
	array[MESH_VAL_BODY_VX] = step->v_body.x;
	array[MESH_VAL_BODY_VY] = step->v_body.y;
	array[MESH_VAL_BODY_VZ] = step->v_body.z;
	array[MESH_VAL_ARRX] = step->v_arr.x;
	array[MESH_VAL_ARRY] = step->v_arr.y;
	array[MESH_VAL_ARRZ] = step->v_arr.z;
	array[MESH_VAL_ARRVINF] = mag_vec3(subtract_vec3(step->v_arr, step->v_body));
	if(step->prev && step->prev->prev) {
		array[MESH_VAL_RPE] = get_flyby_periapsis(step->prev->v_arr, step->v_dep, step->prev->v_body, step->prev->body);
	} else array[MESH_VAL_RPE] = 1e9;
	return array;
}



// void departure_pop_func(MeshPoint2 *mesh_point, void *params_p) {
// 	SegmentGroup *group = params_p;
// 	Body *cb = group->dep_body->orbit.cb;
// 	double jd_dep = mesh_point->pos.x;
// 	double duration = mesh_point->pos.y;
//
// 	Vector3 r0 = osv_from_ephem(group->dep_body->ephem, group->dep_body->num_ephems, jd_dep, cb).r;
// 	OSV osv_arr = osv_from_ephem(group->arr_body->ephem, group->arr_body->num_ephems, jd_dep + duration, cb);
// 	Vector3 r1 = osv_arr.r;
//
// 	Lambert3 lambert_sol = calc_lambert3(r0, r1, duration*86400, cb);
//
// 	double *array = malloc(NUM_PORKCHOP_MESH_VALUE_TYPES * sizeof(double));
// 	array[MESH_VAL_ARRDATE] = jd_dep+duration;
// 	array[MESH_VAL_DUR] = duration;
// 	array[MESH_VAL_DEPX] = lambert_sol.v0.x;
// 	array[MESH_VAL_DEPY] = lambert_sol.v0.y;
// 	array[MESH_VAL_DEPZ] = lambert_sol.v0.z;
// 	array[MESH_VAL_BODY_RX] = osv_arr.r.x;
// 	array[MESH_VAL_BODY_RY] = osv_arr.r.y;
// 	array[MESH_VAL_BODY_RZ] = osv_arr.r.z;
// 	array[MESH_VAL_BODY_VX] = osv_arr.v.x;
// 	array[MESH_VAL_BODY_VY] = osv_arr.v.y;
// 	array[MESH_VAL_BODY_VZ] = osv_arr.v.z;
// 	array[MESH_VAL_ARRX] = lambert_sol.v1.x;
// 	array[MESH_VAL_ARRY] = lambert_sol.v1.y;
// 	array[MESH_VAL_ARRZ] = lambert_sol.v1.z;
// 	array[MESH_VAL_ARRVINF] = mag_vec3(subtract_vec3(lambert_sol.v1, osv_arr.v));
// 	array[MESH_VAL_RPE] = 0;
//
// 	mesh_point->val = array;
// 	mesh_point->num_val = NUM_PORKCHOP_MESH_VALUE_TYPES;
// }
//
// MeshPoint2 * departure_point_func(double jd_dep, double duration, void *params_p) {
// 	SegmentGroup *group = params_p;
// 	Body *cb = group->dep_body->orbit.cb;
//
// 	Vector3 r0 = osv_from_ephem(group->dep_body->ephem, group->dep_body->num_ephems, jd_dep, cb).r;
// 	OSV osv_arr = osv_from_ephem(group->arr_body->ephem, group->arr_body->num_ephems, jd_dep + duration, cb);
// 	Vector3 r1 = osv_arr.r;
//
// 	Lambert3 lambert_sol = calc_lambert3(r0, r1, duration*86400, cb);
//
// 	double *array = malloc(NUM_PORKCHOP_MESH_VALUE_TYPES * sizeof(double));
// 	array[MESH_VAL_ARRDATE] = jd_dep+duration;
// 	array[MESH_VAL_DUR] = duration;
// 	array[MESH_VAL_DEPX] = lambert_sol.v0.x;
// 	array[MESH_VAL_DEPY] = lambert_sol.v0.y;
// 	array[MESH_VAL_DEPZ] = lambert_sol.v0.z;
// 	array[MESH_VAL_BODY_RX] = osv_arr.r.x;
// 	array[MESH_VAL_BODY_RY] = osv_arr.r.y;
// 	array[MESH_VAL_BODY_RZ] = osv_arr.r.z;
// 	array[MESH_VAL_BODY_VX] = osv_arr.v.x;
// 	array[MESH_VAL_BODY_VY] = osv_arr.v.y;
// 	array[MESH_VAL_BODY_VZ] = osv_arr.v.z;
// 	array[MESH_VAL_ARRX] = lambert_sol.v1.x;
// 	array[MESH_VAL_ARRY] = lambert_sol.v1.y;
// 	array[MESH_VAL_ARRZ] = lambert_sol.v1.z;
// 	array[MESH_VAL_ARRVINF] = mag_vec3(subtract_vec3(lambert_sol.v1, osv_arr.v));
// 	array[MESH_VAL_RPE] = 1e9;
//
// 	MeshPoint2 *new_mesh_point = create_mesh_point(vec2(jd_dep, duration), array, NUM_PORKCHOP_MESH_VALUE_TYPES);
//
// 	return new_mesh_point;
// }
//
// void flyby_dur_pop_func(MeshPoint2 *mesh_point, void *params_p) {
// 	SegmentGroup *group = params_p;
//
// 	Quad *quad_at_pos = get_quad_at_position(group->prev->quad, mesh_point->pos);
//
// 	if(!quad_at_pos) {
// 		double *array = malloc(NUM_PORKCHOP_MESH_VALUE_TYPES * sizeof(double));
// 		array[MESH_VAL_ARRDATE] = NAN;
// 		array[MESH_VAL_DUR] = NAN;
// 		mesh_point->val = array;
// 		mesh_point->num_val = NUM_PORKCHOP_MESH_VALUE_TYPES;
// 		return;
// 	}
//
// 	double jd_dep = get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRDATE);
// 	double vinf = get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRVINF);
//
// 	double duration = find_segment_group_lambert_root(jd_dep, group, vinf, 0, 700, 1);
//
// 	double *array = malloc(NUM_PORKCHOP_MESH_VALUE_TYPES * sizeof(double));
// 	array[MESH_VAL_ARRDATE] = duration > 0 ? jd_dep+duration : NAN;
// 	array[MESH_VAL_DUR] = duration > 0 ? duration : NAN;
//
// 	mesh_point->val = array;
// 	mesh_point->num_val = NUM_PORKCHOP_MESH_VALUE_TYPES;
// }
//
// MeshPoint2 * flyby_dur_func(double jd_dep0, double dur0, void *params_p) {
// 	SegmentGroup *group = params_p;
// 	Vector2 pos = vec2(jd_dep0, dur0);
//
// 	Quad *quad_at_pos = get_quad_at_position(group->prev->quad, pos);
//
// 	if(!quad_at_pos) {
// 		double *array = malloc(NUM_PORKCHOP_MESH_VALUE_TYPES * sizeof(double));
// 		array[MESH_VAL_ARRDATE] = NAN;
// 		array[MESH_VAL_DUR] = NAN;
//
// 		return create_mesh_point(pos, array, NUM_PORKCHOP_MESH_VALUE_TYPES);
// 	}
//
// 	double jd_dep = get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_ARRDATE);
// 	double vinf = get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_ARRVINF);
//
// 	double duration = find_segment_group_lambert_root(jd_dep, group, vinf, 0, 700, 1);
//
// 	double *array = malloc(NUM_PORKCHOP_MESH_VALUE_TYPES * sizeof(double));
// 	array[MESH_VAL_ARRDATE] = duration > 0 ? jd_dep+duration : NAN;
// 	array[MESH_VAL_DUR] = duration > 0 ? duration : NAN;
//
// 	return create_mesh_point(pos, array, NUM_PORKCHOP_MESH_VALUE_TYPES);
// }
//
// void flyby_rpe_pop_func(MeshPoint2 *mesh_point, void *params_p) {
// 	SegmentGroup *group = params_p;
// 	Body *cb = group->dep_body->orbit.cb;
//
// 	double jd_arr = mesh_point->val[MESH_VAL_ARRDATE];
// 	double duration = mesh_point->val[MESH_VAL_DUR];
// 	double jd_dep = jd_arr-duration;
//
// 	OSV osv_dep = osv_from_ephem(group->dep_body->ephem, group->dep_body->num_ephems, jd_dep, cb);
//
// 	OSV osv_arr = osv_from_ephem(group->arr_body->ephem, group->arr_body->num_ephems, jd_arr, cb);
// 	Lambert3 lambert_sol = calc_lambert3(osv_dep.r, osv_arr.r, duration*86400, cb);
//
// 	double *array = mesh_point->val;
// 	array[MESH_VAL_DEPX] = lambert_sol.v0.x;
// 	array[MESH_VAL_DEPY] = lambert_sol.v0.y;
// 	array[MESH_VAL_DEPZ] = lambert_sol.v0.z;
// 	array[MESH_VAL_BODY_RX] = osv_arr.r.x;
// 	array[MESH_VAL_BODY_RY] = osv_arr.r.y;
// 	array[MESH_VAL_BODY_RZ] = osv_arr.r.z;
// 	array[MESH_VAL_BODY_VX] = osv_arr.v.x;
// 	array[MESH_VAL_BODY_VY] = osv_arr.v.y;
// 	array[MESH_VAL_BODY_VZ] = osv_arr.v.z;
// 	array[MESH_VAL_ARRX] = lambert_sol.v1.x;
// 	array[MESH_VAL_ARRY] = lambert_sol.v1.y;
// 	array[MESH_VAL_ARRZ] = lambert_sol.v1.z;
// 	array[MESH_VAL_ARRVINF] = mag_vec3(subtract_vec3(lambert_sol.v1, osv_arr.v));
//
// 	Quad *quad_at_pos = get_quad_at_position(group->prev->quad, mesh_point->pos);
//
// 	if(quad_at_pos) {
// 		Vector3 v_arr = vec3(
// 			get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRX),
// 			get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRY),
// 			get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRZ)
// 			);
//
// 		array[MESH_VAL_RPE] = get_flyby_periapsis(v_arr, lambert_sol.v0, osv_dep.v, group->dep_body);
// 	} else {
// 		array[MESH_VAL_RPE] = -1;
// 	}
// }

MeshPoint2 * test_next(double jd_dep0, double duration0, void *params_p) {
	Vector2 pos = vec2(jd_dep0, duration0);
	SegmentGroup *group = params_p;
	Body *cb = group->dep_body->orbit.cb;

	Quad *quad_at_pos = get_quad_at_position(group->prev->quad, pos);

	double jd_dep = get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_ARRDATE);
	double vinf = get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_ARRVINF);
	double left_x = 0, right_x = 0;
	double dt0 = interpolate_from_sorted_data_array2(group->conj_opp_bdr.lower_bdrs[0], jd_dep)*86400;
	double dt1 = interpolate_from_sorted_data_array2(group->conj_opp_bdr.upper_bdrs[0], jd_dep)*86400;

	OSV osv_dep = osv_from_ephem(group->dep_body->ephem, group->dep_body->num_ephems, jd_dep, cb);
	find_lambert_root(osv_dep, jd_dep, group->dep_body, group->arr_body, group->system, dt0, dt1, vinf, NAN, &left_x, &right_x, 1);
	double duration = left_x / 86400;

	OSV osv_arr = osv_from_ephem(group->arr_body->ephem, group->arr_body->num_ephems, jd_dep + duration, cb);
	Lambert3 lambert_sol = calc_lambert3(osv_dep.r, osv_arr.r, duration*86400, cb);

	double *array = malloc(NUM_PORKCHOP_MESH_VALUE_TYPES * sizeof(double));
	array[MESH_VAL_ARRDATE] = jd_dep+duration;
	array[MESH_VAL_DUR] = duration;
	array[MESH_VAL_DEPX] = lambert_sol.v0.x;
	array[MESH_VAL_DEPY] = lambert_sol.v0.y;
	array[MESH_VAL_DEPZ] = lambert_sol.v0.z;
	array[MESH_VAL_BODY_RX] = osv_arr.r.x;
	array[MESH_VAL_BODY_RY] = osv_arr.r.y;
	array[MESH_VAL_BODY_RZ] = osv_arr.r.z;
	array[MESH_VAL_BODY_VX] = osv_arr.v.x;
	array[MESH_VAL_BODY_VY] = osv_arr.v.y;
	array[MESH_VAL_BODY_VZ] = osv_arr.v.z;
	array[MESH_VAL_ARRX] = lambert_sol.v1.x;
	array[MESH_VAL_ARRY] = lambert_sol.v1.y;
	array[MESH_VAL_ARRZ] = lambert_sol.v1.z;
	array[MESH_VAL_ARRVINF] = mag_vec3(subtract_vec3(lambert_sol.v1, osv_arr.v));

	if(duration >= dt0/86400) {
		Vector3 v_arr = vec3(
			get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_ARRX),
			get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_ARRY),
			get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_ARRZ)
			);
		Vector3 v_body = vec3(
			get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_BODY_VX),
			get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_BODY_VY),
			get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_BODY_VZ)
			);


		array[MESH_VAL_RPE] = get_flyby_periapsis(v_arr, lambert_sol.v0, v_body, group->dep_body);

		// if(array[MESH_VAL_RPE] > 3e6) {
		// 	printf("----------- %f  %f  %f  %f  %f\n", array[MESH_VAL_RPE]/1e3, duration, mag_vec3(subtract_vec3(v_arr, v_body)), mag_vec3(subtract_vec3(lambert_sol.v0, v_body)), vinf);
		// } else {
		// 	// printf("-- %f  %f  %f  %f  %f\n", array[MESH_VAL_RPE]/1e3, duration, mag_vec3(subtract_vec3(v_arr, v_body)), mag_vec3(subtract_vec3(lambert_sol.v0, v_body)), vinf);
		// }
	} else {
		array[MESH_VAL_RPE] = 0;
	}

	MeshPoint2 *new_mesh_point = create_mesh_point(pos, array, NUM_PORKCHOP_MESH_VALUE_TYPES);

	return new_mesh_point;
}

MeshPoint2 * test_next_dur(double jd_dep0, double duration0, void *params_p) {
	Vector2 pos = vec2(jd_dep0, duration0);
	SegmentGroup *group = params_p;
	Body *cb = group->dep_body->orbit.cb;

	Quad *quad_at_pos = get_quad_at_position(group->prev->quad, pos);

	double jd_dep = get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_ARRDATE);
	double vinf = get_quad_interpolated_value(quad_at_pos, pos, MESH_VAL_ARRVINF);
	double left_x = 0, right_x = 0;
	double dt0 = interpolate_from_sorted_data_array2(group->conj_opp_bdr.lower_bdrs[0], jd_dep)*86400;
	double dt1 = interpolate_from_sorted_data_array2(group->conj_opp_bdr.upper_bdrs[0], jd_dep)*86400;

	OSV osv_dep = osv_from_ephem(group->dep_body->ephem, group->dep_body->num_ephems, jd_dep, cb);
	find_lambert_root(osv_dep, jd_dep, group->dep_body, group->arr_body, group->system, dt0, dt1, vinf, NAN, &left_x, &right_x, 1);
	double duration = left_x / 86400;
	if(duration <= dt0/86400) duration = 0;

	double *array = malloc(NUM_PORKCHOP_MESH_VALUE_TYPES * sizeof(double));
	array[MESH_VAL_ARRDATE] = duration > 0 ? jd_dep+duration : NAN;
	array[MESH_VAL_DUR] = duration > 0 ? duration : NAN;

	MeshPoint2 *new_mesh_point = create_mesh_point(pos, array, NUM_PORKCHOP_MESH_VALUE_TYPES);

	return new_mesh_point;
}

void test_populate_next(MeshPoint2 *mesh_point, void *params_p) {
	SegmentGroup *group = params_p;
	Body *cb = group->dep_body->orbit.cb;

	Quad *quad_at_pos = get_quad_at_position(group->prev->quad, mesh_point->pos);

	double jd_dep = get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRDATE);
	double vinf = get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRVINF);
	double left_x = 0, right_x = 0;
	double dt0 = interpolate_from_sorted_data_array2(group->conj_opp_bdr.lower_bdrs[0], jd_dep)*86400;
	double dt1 = interpolate_from_sorted_data_array2(group->conj_opp_bdr.upper_bdrs[0], jd_dep)*86400;

	OSV osv_dep = osv_from_ephem(group->dep_body->ephem, group->dep_body->num_ephems, jd_dep, cb);
	find_lambert_root(osv_dep, jd_dep, group->dep_body, group->arr_body, group->system, dt0, dt1, vinf, NAN, &left_x, &right_x, 1);
	double duration = left_x / 86400;

	OSV osv_arr = osv_from_ephem(group->arr_body->ephem, group->arr_body->num_ephems, jd_dep + duration, cb);
	Lambert3 lambert_sol = calc_lambert3(osv_dep.r, osv_arr.r, duration*86400, cb);

	double *array = malloc(NUM_PORKCHOP_MESH_VALUE_TYPES * sizeof(double));
	array[MESH_VAL_ARRDATE] = jd_dep+duration;
	array[MESH_VAL_DUR] = duration;
	array[MESH_VAL_DEPX] = lambert_sol.v0.x;
	array[MESH_VAL_DEPY] = lambert_sol.v0.y;
	array[MESH_VAL_DEPZ] = lambert_sol.v0.z;
	array[MESH_VAL_BODY_RX] = osv_arr.r.x;
	array[MESH_VAL_BODY_RY] = osv_arr.r.y;
	array[MESH_VAL_BODY_RZ] = osv_arr.r.z;
	array[MESH_VAL_BODY_VX] = osv_arr.v.x;
	array[MESH_VAL_BODY_VY] = osv_arr.v.y;
	array[MESH_VAL_BODY_VZ] = osv_arr.v.z;
	array[MESH_VAL_ARRX] = lambert_sol.v1.x;
	array[MESH_VAL_ARRY] = lambert_sol.v1.y;
	array[MESH_VAL_ARRZ] = lambert_sol.v1.z;
	array[MESH_VAL_ARRVINF] = mag_vec3(subtract_vec3(lambert_sol.v1, osv_arr.v));

	if(duration >= dt0/86400) {
		Vector3 v_arr = vec3(
			get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRX),
			get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRY),
			get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRZ)
			);
		Vector3 v_body = vec3(
			get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_BODY_VX),
			get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_BODY_VY),
			get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_BODY_VZ)
			);


		array[MESH_VAL_RPE] = get_flyby_periapsis(v_arr, lambert_sol.v0, v_body, group->dep_body);

	} else {
		array[MESH_VAL_RPE] = 0;
	}

	mesh_point->val = array;
	mesh_point->num_val = NUM_PORKCHOP_MESH_VALUE_TYPES;
}

void test_populate_next_dur(MeshPoint2 *mesh_point, void *params_p) {
	SegmentGroup *group = params_p;
	Body *cb = group->dep_body->orbit.cb;

	Quad *quad_at_pos = get_quad_at_position(group->prev->quad, mesh_point->pos);

	double jd_dep = get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRDATE);
	double vinf = get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRVINF);
	double left_x = 0, right_x = 0;
	double dt0 = interpolate_from_sorted_data_array2(group->conj_opp_bdr.lower_bdrs[0], jd_dep)*86400;
	double dt1 = interpolate_from_sorted_data_array2(group->conj_opp_bdr.upper_bdrs[0], jd_dep)*86400;

	OSV osv_dep = osv_from_ephem(group->dep_body->ephem, group->dep_body->num_ephems, jd_dep, cb);
	find_lambert_root(osv_dep, jd_dep, group->dep_body, group->arr_body, group->system, dt0, dt1, vinf, NAN, &left_x, &right_x, 1);
	double duration = left_x / 86400;
	if(duration <= dt0/86400) duration = 0;

	double *array = malloc(NUM_PORKCHOP_MESH_VALUE_TYPES * sizeof(double));
	array[MESH_VAL_ARRDATE] = duration > 0 ? jd_dep+duration : NAN;
	array[MESH_VAL_DUR] = duration > 0 ? duration : NAN;

	mesh_point->val = array;
	mesh_point->num_val = NUM_PORKCHOP_MESH_VALUE_TYPES;
}

void test_populate_next_from_dur(MeshPoint2 *mesh_point, void *params_p) {
	SegmentGroup *group = params_p;
	Body *cb = group->dep_body->orbit.cb;

	Quad *quad_at_pos = get_quad_at_position(group->prev->quad, mesh_point->pos);

	double jd_arr = mesh_point->val[MESH_VAL_ARRDATE];
	double duration = mesh_point->val[MESH_VAL_DUR];
	double jd_dep = jd_arr-duration;

	OSV osv_dep = osv_from_ephem(group->dep_body->ephem, group->dep_body->num_ephems, jd_dep, cb);

	OSV osv_arr = osv_from_ephem(group->arr_body->ephem, group->arr_body->num_ephems, jd_arr, cb);
	Lambert3 lambert_sol = calc_lambert3(osv_dep.r, osv_arr.r, duration*86400, cb);

	double *array = mesh_point->val;
	array[MESH_VAL_DEPX] = lambert_sol.v0.x;
	array[MESH_VAL_DEPY] = lambert_sol.v0.y;
	array[MESH_VAL_DEPZ] = lambert_sol.v0.z;
	array[MESH_VAL_BODY_RX] = osv_arr.r.x;
	array[MESH_VAL_BODY_RY] = osv_arr.r.y;
	array[MESH_VAL_BODY_RZ] = osv_arr.r.z;
	array[MESH_VAL_BODY_VX] = osv_arr.v.x;
	array[MESH_VAL_BODY_VY] = osv_arr.v.y;
	array[MESH_VAL_BODY_VZ] = osv_arr.v.z;
	array[MESH_VAL_ARRX] = lambert_sol.v1.x;
	array[MESH_VAL_ARRY] = lambert_sol.v1.y;
	array[MESH_VAL_ARRZ] = lambert_sol.v1.z;
	array[MESH_VAL_ARRVINF] = mag_vec3(subtract_vec3(lambert_sol.v1, osv_arr.v));

	Vector3 v_arr = vec3(
		get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRX),
		get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRY),
		get_quad_interpolated_value(quad_at_pos, mesh_point->pos, MESH_VAL_ARRZ)
		);


	array[MESH_VAL_RPE] = get_flyby_periapsis(v_arr, lambert_sol.v0, osv_dep.v, group->dep_body);
}

void extrapolate_quad_points(Quad *quad, Boundary *bdr, QuadPointFunc *point_func) {
	MeshPoint2 *corners[] = {
		quad->corner[QUAD_NW],
		quad->corner[QUAD_NE],
		quad->corner[QUAD_SE],
		quad->corner[QUAD_SW]
	};

	u_int8_t mask = 0;
	int num = 0;

	for(int i = 0; i < 4; i++) {
		if(isnan(corners[i]->val[0])) {
			mask |= 1U << i;
			num++;
		}
	}

	if(num == 1) {
		int idx_interp = 0;
		int idx[3];
		int num_idx = 0;
		for(int i = 0; i < 4; i++) {
			if(!(mask & (1U << i))) idx[num_idx++] = i;
			else idx_interp = i;
		}

		for(int i = 0; i < corners[0]->num_val; i++) {
			Vector3 p[3];
			for(int j = 0; j < 3; j++) {
				p[j] = vec3(corners[idx[j]]->pos.x, corners[idx[j]]->pos.y, corners[idx[j]]->val[i]);
			}
			corners[idx_interp]->val[i] = get_triangle_interpolated_value(p[0], p[1], p[2], corners[idx_interp]->pos);
		}
	}

	if(num == 2 && false) {
		for(int idx = 0; idx < 4; idx++) {
			if(!(mask & (1U << idx))) continue;

			int neighbour;
			if(mask & (1U << ((idx+1)%4))) neighbour = (idx+1)%4;
			else neighbour = (idx-1)%4;

			double weight = 0.5;
			double temp_x, temp_y;

			do {
				temp_x = (corners[idx]->pos.x * (1-weight)) + (corners[neighbour]->pos.x * (weight));
				temp_y = (corners[idx]->pos.y * (1-weight)) + (corners[neighbour]->pos.y * (weight));
				weight /= 2;
			} while(!is_point_inside_boundary(vec2(temp_x, temp_y), *bdr) && weight > 1e-9);

			MeshPoint2 *temp_mesh_point = point_func->func(temp_x, temp_y, point_func->params);

			for(int i = 0; i < corners[0]->num_val; i++) {
				double diff_x = corners[neighbour]->pos.x - corners[idx]->pos.x;
				double diff_y = corners[neighbour]->pos.y - corners[idx]->pos.y;
				double diff_ratio = diff_x > diff_y ? (temp_x-corners[idx]->pos.x)/diff_x : (temp_y-corners[idx]->pos.y)/diff_y;
				corners[neighbour]->val[i] = corners[idx]->val[i] + (corners[idx]->val[i]-temp_mesh_point->val[i])*diff_ratio;
			}
			free_mesh_point(temp_mesh_point);
		}
	}

	if(num == 3) {
		int idx = 0;
		for(int i = 0; i < 4; i++) {
			if(!(mask & (1U << i))) idx = i;
		}

		int opp_idx = (idx+2) % 4;
		double x_w = 0.5, y_w = 0.5;
		double temp_x, temp_y;

		do {
			temp_x = (corners[idx]->pos.x * (1-x_w)) + (corners[opp_idx]->pos.x * (x_w));
			x_w /= 2;
		} while(!is_point_inside_boundary(vec2(temp_x, corners[idx]->pos.y), *bdr));

		do {
			temp_y = (corners[idx]->pos.y * (1-y_w)) + (corners[opp_idx]->pos.y * (y_w));
			y_w /= 2;
		} while(!is_point_inside_boundary(vec2(corners[idx]->pos.x, temp_y), *bdr));

		MeshPoint2 *temp_mesh_points[2] = {
			point_func->func(temp_x, corners[idx]->pos.y, point_func->params),
			point_func->func(corners[idx]->pos.x, temp_y, point_func->params)
		};

		for(int i = 0; i < corners[0]->num_val; i++) {
			Vector3 p[3] = {
				vec3(corners[idx]->pos.x, corners[idx]->pos.y, corners[idx]->val[i]),
				vec3(temp_mesh_points[0]->pos.x, temp_mesh_points[0]->pos.y, temp_mesh_points[0]->val[i]),
				vec3(temp_mesh_points[1]->pos.x, temp_mesh_points[1]->pos.y, temp_mesh_points[1]->val[i]),
			};
			for(int j = 0; j < 4; j++) {
				if(j == idx) continue;
				corners[j]->val[i] = get_triangle_interpolated_value(p[0], p[1], p[2], corners[j]->pos);
			}
		}

		free_mesh_point(temp_mesh_points[0]);
		free_mesh_point(temp_mesh_points[1]);
	}
}

typedef struct ErrorFuncParams_ {
	double max_error;
	int val_idx;
} ErrorFuncParams;

typedef struct BoundaryFuncParams_ {
	Boundary soft_bdr, hard_bdr;
} BoundaryFuncParams;

bool quad_test_is_in_bounds_function(Quad *quad, void *params_p) {
	BoundaryFuncParams *params = params_p;

	// bool is_croosed_by_bounds = is_quad_crossed_by_line(quad, group->group_bdr.upper_bdrs[0]) || is_quad_crossed_by_line(quad, group->group_bdr.lower_bdrs[0]);
	//
	// if(quad->center->pos.y < interpolate_from_sorted_data_array(group->group_bdr.lower_bdrs[0], quad->center->pos.x)) {
	// 	if(!is_croosed_by_bounds) return false;
	// }
	// if(quad->center->pos.y > interpolate_from_sorted_data_array(group->group_bdr.upper_bdrs[0], quad->center->pos.x)) {
	// 	if(!is_croosed_by_bounds) return false;
	// }
	//
	// if(is_croosed_by_bounds) {
	// 	set_quad_flag(quad, QUAD_FLAG_SPLIT);
	// }
	//
	//
	//
	// // inverse also catches NAN for interpolation if line x is too short
	// if( !(quad->center->pos.y >= interpolate_from_sorted_data_array(params->depdv_lower_boundary, quad->center->pos.x)) ||
	// 	!(quad->center->pos.y <= interpolate_from_sorted_data_array(params->depdv_upper_boundary, quad->center->pos.x))) {
	//
	// 	for(int i = 0; i < 4; i++) {
	// 		if( (quad->corner[i]->pos.y >= interpolate_from_sorted_data_array(params->depdv_lower_boundary, quad->corner[i]->pos.x)) &&
	// 			(quad->corner[i]->pos.y <= interpolate_from_sorted_data_array(params->depdv_upper_boundary, quad->corner[i]->pos.x))) return true;
	// 	}
	//
	// 	if(!is_quad_crossed_by_line(quad, params->depdv_lower_boundary) && !is_quad_crossed_by_line(quad, params->depdv_upper_boundary)) return false;
	// }
	//
	// return true;
	return is_quad_inside_boundary(quad, params->soft_bdr);
}

bool quad_in_bounds_function(Quad *quad, void *params_p) {
	BoundaryFuncParams *params = params_p;
	return is_quad_inside_boundary(quad, params->soft_bdr);
}


bool quad_test_abs_error_function(Quad *quad, void *params_p) {
	ErrorFuncParams *params = params_p;

	double interp_val = get_quad_interpolated_value(quad, quad->center->pos, params->val_idx);
	double e = fabs(interp_val - quad->center->val[params->val_idx]);

	return e > params->max_error;
}

bool quad_test_rel_error_function(Quad *quad, void *params_p) {
	ErrorFuncParams *params = params_p;

	double interp_val = get_quad_interpolated_value(quad, quad->center->pos, params->val_idx);
	double val = quad->center->val[params->val_idx];
	double e = interp_val > val ? interp_val / val : val / interp_val;

	return e > (params->max_error+1);
}

bool quad_test_nan_val_function(Quad *quad, void *params_p) {
	ErrorFuncParams *params = params_p;
	bool has_nan = false;
	for(int i = 0; i < 4; i++) {
		if(isnan(quad->corner[i]->val[params->val_idx])) has_nan = true;
	}
	if(isnan(quad->center->val[params->val_idx])) has_nan = true;
	return has_nan;
}

bool quad_test_vinf_arr(Quad *quad, void *params_p) {
	ErrorFuncParams *params = params_p;

	double vinf = quad->center->val[MESH_VAL_ARRVINF];

	// vinf test
	double interp_vinf = get_quad_interpolated_value(quad, quad->center->pos, MESH_VAL_ARRVINF);
	double e_vinf = fabs(interp_vinf - vinf);
	if(e_vinf > params->max_error) return true;

	// vinf = |v_arr| test
	Vector3 interp_v_arr = vec3(
		get_quad_interpolated_value(quad, quad->center->pos, MESH_VAL_ARRX),
		get_quad_interpolated_value(quad, quad->center->pos, MESH_VAL_ARRY),
		get_quad_interpolated_value(quad, quad->center->pos, MESH_VAL_ARRZ)
		);
	Vector3 interp_v_body = vec3(
		get_quad_interpolated_value(quad, quad->center->pos, MESH_VAL_BODY_VX),
		get_quad_interpolated_value(quad, quad->center->pos, MESH_VAL_BODY_VY),
		get_quad_interpolated_value(quad, quad->center->pos, MESH_VAL_BODY_VZ)
		);
	Vector3 interp_vinf_varr = subtract_vec3(interp_v_arr, interp_v_body);
	double interp_vinf_from_varr = mag_vec3(interp_vinf_varr);
	double e_varr = fabs(interp_vinf_from_varr - vinf);
	if(e_varr > params->max_error) return true;

	// v_arr angle test
	Vector3 v_arr = vec3(
		quad->center->val[MESH_VAL_ARRX],
		quad->center->val[MESH_VAL_ARRY],
		quad->center->val[MESH_VAL_ARRZ]
		);
	Vector3 v_body = vec3(
		quad->center->val[MESH_VAL_BODY_VX],
		quad->center->val[MESH_VAL_BODY_VY],
		quad->center->val[MESH_VAL_BODY_VZ]
		);
	Vector3 vinf_varr = subtract_vec3(v_arr, v_body);
	double angle = angle_vec3_vec3(interp_vinf_varr, vinf_varr);
	double e_angle = rad2deg(angle);
	if(e_angle > params->max_error) return true;

	return false;
}

int match_to_boundary(Quad *quad, void *params_p, QuadPointFunc *point_func, int min_rf_level, int max_rf_level, bool rm_hard_bdr_crossed) {
	BoundaryFuncParams *params = params_p;
	// Datetime date = {1965, 12, 3};
	// Datetime date = {1965, 11, 24};
	// double jd_date = convert_date_JD(date);
	// if(quad->corner[QUAD_NW]->pos.x > jd_date && quad->corner[QUAD_NW]->pos.y < 166 && quad->corner[QUAD_SW]->pos.y > 148) {
	// 	for(int i = 0; i < 4; i++) {
	// 		print_date(convert_JD_date(quad->corner[i]->pos.x, DATE_ISO), 0);
	// 		printf("  |  %f\n", quad->corner[i]->pos.y);
	// 	}
	// }

	if(!is_quad_inside_boundary(quad, params->soft_bdr)) {
		free_quad(quad, true); return 0;
	}

	QuadList *quad_list = create_quad_list();

	bool is_crossed_by_bounds = false;
	int num_splits = 0;
	if(is_quad_flag(quad, QUAD_FLAG_IS_LEAF) && quad->rf_level < min_rf_level) {
		num_splits += split_quad(quad, point_func, quad_list);
	} else {
		for(int i = 0; i < params->hard_bdr.num; i++) {
			if(is_quad_crossed_by_line(quad, params->hard_bdr.upper_bdrs[i]) || is_quad_crossed_by_line(quad, params->hard_bdr.lower_bdrs[i])) {
				is_crossed_by_bounds = true;
				break;
			}
		}
	}

	if(is_quad_flag(quad, QUAD_FLAG_IS_LEAF) && is_crossed_by_bounds) {
		if(quad->rf_level < max_rf_level) num_splits += split_quad(quad, point_func, quad_list);
		else if(rm_hard_bdr_crossed) free_quad(quad, true);
	}

	if(!is_quad_flag(quad, QUAD_FLAG_IS_LEAF)) {
		for(int i = 0; i < 4; i++) {
			if(quad->subquads[i]) {
				num_splits += match_to_boundary(quad->subquads[i], params_p, point_func, min_rf_level, max_rf_level, rm_hard_bdr_crossed);
			}
		}
		// last 4 elements in quad list are quad's subquads
		for(int i = 0; i < (int) quad_list->num-4; i++) {
			if(quad_list->quad[i]) {
				if(!is_quad_inside_boundary(quad_list->quad[i], params->soft_bdr)) {
					free_quad(quad_list->quad[i], true);
				}
			}
		}
	}

	free_quad_list(quad_list);

	return num_splits;
}

int match_to_valid(Quad *quad, void *params_p, QuadPointFunc *point_func, int min_rf_level, int max_rf_level, bool rm_hard_bdr_crossed) {
	BoundaryFuncParams *params = params_p;

	if(!is_quad_inside_boundary(quad, params->soft_bdr)) {
		free_quad(quad, true); return 0;
	}

	bool is_crossed_by_bounds = false;
	int num_splits = 0;
	if(is_quad_flag(quad, QUAD_FLAG_IS_LEAF) && quad->rf_level < min_rf_level) {
		num_splits += split_quad(quad, point_func, NULL);
	} else {
		for(int i = 0; i < params->hard_bdr.num; i++) {
			if(is_quad_crossed_by_line(quad, params->hard_bdr.upper_bdrs[i]) || is_quad_crossed_by_line(quad, params->hard_bdr.lower_bdrs[i])) {
				is_crossed_by_bounds = true;
				break;
			}
		}
	}

	if(is_quad_flag(quad, QUAD_FLAG_IS_LEAF) && is_crossed_by_bounds) {
		if(quad->rf_level < max_rf_level) num_splits += split_quad(quad, point_func, NULL);
		else free_quad(quad, true);
	}

	if(!is_quad_flag(quad, QUAD_FLAG_IS_LEAF)) {
		for(int i = 0; i < 4; i++) {
			if(quad->subquads[i]) {
				num_splits += match_to_valid(quad->subquads[i], params_p, point_func, min_rf_level, max_rf_level, rm_hard_bdr_crossed);
			}
		}
	}

	return num_splits;
}

// dt --> inf
Vector2 departure_true_anomaly_at_max_dt2(double r0, double r1, double delta_ta) {
	double min_arr_ta;
	Vector2 p1 = {r0, 0};
	Vector2 p2 = {cos(delta_ta)*r1, sin(delta_ta)*r1};
	double pxr = (p2.x-p1.x)/(r1 - r0);
	double pyr = (p2.y-p1.y)/(r1 - r0);
	double p = (2*pxr)/(pxr*pxr + pyr*pyr);
	double q = (1-pyr*pyr)/(pxr*pxr + pyr*pyr);

	// IF NAN IN 2D TRANSFER CALC, LOOK HERE. SQRT SHOULD NOT GET NEGATIVE
	double inside_sqrt = p*p/4 - q;
	if(inside_sqrt < 0) inside_sqrt *= -1;

	double mx1 = -p/2 - sqrt(inside_sqrt);
	double mx2 = -p/2 + sqrt(inside_sqrt);

	Vector2 m_n[] = {
		{mx1, +sqrt(1-mx1*mx1)},
		{mx1, -sqrt(1-mx1*mx1)},
		{mx2, +sqrt(1-mx2*mx2)},
		{mx2, -sqrt(1-mx2*mx2)}
	};

	double m_ml_dot[4];

	// dot product of m and ml should be 0, due to imprecision not accurately 0 -> find smallest of the pairs
	// pair (0,1) and (2,3) (see above; two times two solutions of square root)
	for(int i = 0; i < 4; i++) m_ml_dot[i] = m_n[i].x*m_n[i].x+pxr*m_n[i].x+m_n[i].y*m_n[i].y+pyr*m_n[i].y;
	if(fabs(m_ml_dot[1]) < fabs(m_ml_dot[0])) m_n[0] = m_n[1];
	m_n[1] = fabs(m_ml_dot[2]) < fabs(m_ml_dot[3]) ? m_n[2] : m_n[3];

	double dt_inf_ta0 = 0, ell_hyp_thresh_ta0 = 0;

	for(int i = 0; i < 2; i++) {
		min_arr_ta = angle_ccw_vec2_vec2(p1, m_n[i]);
		double min_theta2 = angle_ccw_vec2_vec2(p2, m_n[i]);
		if(min_arr_ta > min_theta2) {
			dt_inf_ta0 = pi_norm(min_arr_ta);
		} else {
			ell_hyp_thresh_ta0 = pi_norm(min_arr_ta);
		}
	}
	return vec2(dt_inf_ta0, ell_hyp_thresh_ta0);
}

Orbit lambert_step(double r0, double r1, double ta0, double delta_ta, Body *body) {
	ta0 = pi_norm(ta0);
	double ta1 = pi_norm(ta0 + delta_ta);
	double e = (r1 - r0) / (r0 * cos(ta0) - r1*cos(ta1));

	// if(e < 0 || e >= 1) return constr_orbit_from_elements(0, e, 0, 0, 0, 0, body);

	double rp = r0*(1 + e * cos(ta0))/(1 + e);
	if(rp <= 0) rp = 1e-10;
	double a = rp/(1-e);
	double n = sqrt(body->mu / pow(fabs(a),3));

	double t1,t2,dt;
	double T = 2*M_PI/n;
	double E1 = acos((e + cos(ta0))/(1 + e*cos(ta0)));
	t1 = (E1 - e * sin(E1)) / n;
	if(ta0 > M_PI) t1 = T - t1;
	double E2 = acos((e + cos(ta1))/(1 + e*cos(ta1)));
	t2 = (E2 - e * sin(E2)) / n;
	if(ta1 > M_PI) t2 = T - t2;
	dt = ta0 < ta1 ? t2 - t1 : T - t1 + t2;

	return constr_orbit_from_elements(a, e, 0, T, dt, ta0, body);
}

int TOTAL_NUM_OF_ITERATIONS = 0;

Lambert2 lambert_solve(double r0, double r1, double delta_ta, double target_dt, int num_waiting_orbits, bool right_branch, Body *cb) {
	Vector2 limit_ta = departure_true_anomaly_at_max_dt2(r0, r1, delta_ta);

	double min_ta0 = r0 > r1 ? limit_ta.x : limit_ta.y;
	double max_ta0 = r0 > r1 ? limit_ta.y : limit_ta.x;

	if(min_ta0 > max_ta0) min_ta0 -= 2*M_PI;

	DataArray2 *dt_array = data_array2_create();

	if(num_waiting_orbits > 0) {
		data_array2_insert_new(dt_array, vec2(min_ta0, 1e100));
		data_array2_insert_new(dt_array, vec2(max_ta0, 1e100));
	} else {
		data_array2_insert_new(dt_array, vec2(min_ta0, r1/r0 > 1 ? -target_dt : 1e100));
		data_array2_insert_new(dt_array, vec2(max_ta0, r1/r0 > 1 ? 1e100 : -target_dt));
	}

	// true anomaly of r0, theta1 not normed to pi and true anomaly of r1
	double ta0_pun;

	double dt, T;
	double a = 0, e = -1;
	Orbit orbit;

	enum LAMBERT_SOLVER_SUCCESS success = LAMBERT_MAX_ITERATIONS;

	for(int i = 0; i < 100; i++) {
		if(num_waiting_orbits == 0) {
			ta0_pun = root_finder_monot_func_next_x(dt_array, 0.01, 1e-20);
		} else {
			if(!can_be_negative_monot_deriv(dt_array)) {
				// printf("- Iterations: %d\n", i);
				break;
			}
			ta0_pun = root_finder_single_minimum_func_next_x(dt_array, !right_branch, 0.25, 1e-20);
			// ta0_pun = root_finder_monot_deriv_next_x(dt_array, !right_branch);
		}
		// printf("%f\n", rad2deg(ta0_pun));
		if(i > 3 && isnan(ta0_pun)) { success = LAMBERT_IMPRECISION; break;}	// increments are 0 (due to imprecision)
		TOTAL_NUM_OF_ITERATIONS++;
		orbit = lambert_step(r0, r1, ta0_pun, delta_ta, cb);
		a = orbit.a;
		e = orbit.e;
		dt = orbit.arg_peri;
		T = orbit.raan;

		dt += T*num_waiting_orbits;

		data_array2_insert_new(dt_array, vec2(ta0_pun, dt - target_dt));

		if(fabs(target_dt-dt) < 1) {
			// printf("Iterations: %d\n", i+1);
			success = LAMBERT_SUCCESS;
			break;
		}
	}

	data_array2_free(dt_array);
	Lambert2 solution = {constr_orbit_from_elements(a, e, 0, 0, 0, 0, cb), pi_norm(ta0_pun), pi_norm(ta0_pun+delta_ta), success};
	return solution;
}

typedef struct Lambert2Solution {
	Orbit orbit;                         /**< Orbit resulting from Lambert solution */
	double true_anomaly0;                /**< Initial true anomaly [radians] */
	double true_anomaly1;                /**< Final true anomaly [radians] */
	int num_waiting_orbits;
	bool left_branch;
	bool prograde;
} Lambert2Solution;

typedef struct Lambert2Solutions {
	Lambert2Solution *solutions;
	int num_solutions;
} Lambert2Solutions;

typedef struct Lambert3Solution {
	Vector3 r0, v0;                     /**< Initial position and velocity vectors */
	Vector3 r1, v1;                     /**< Final position and velocity vectors */
	Orbit orbit;                        /**< Orbit resulting from Lambert solution */
	int num_waiting_orbits;
	bool left_branch;
	bool prograde;
} Lambert3Solution;

typedef struct Lambert3Solutions {
	Lambert3Solution *solutions;
	int num_solutions;
} Lambert3Solutions;

Lambert2 lambert2_(DataArray2 *dt_array, DataArray2 *period_array, double r0, double r1, double delta_ta, int num_waiting_orbits, double target_dt, bool left_branch, Body *cb) {
	double ta0_pun = 0;
	enum LAMBERT_SOLVER_SUCCESS success = LAMBERT_MAX_ITERATIONS;
	double a = 0;
	double e = -1;

	for(int i = 0; i < 100; i++) {
		if(num_waiting_orbits == 0) {
			ta0_pun = root_finder_monot_func_next_x(dt_array, 0.01, 1e-20);
		} else {
			if(!can_be_negative_monot_deriv(dt_array)) {
				// printf("- Iterations: %d\n", i);
				break;
			}
			ta0_pun = root_finder_single_minimum_func_next_x(dt_array, left_branch, 0.25, 1e-20);
		}
		if(isnan(ta0_pun)) { success = LAMBERT_IMPRECISION; break;}	// increments are 0 (due to imprecision)
		TOTAL_NUM_OF_ITERATIONS++;
		Orbit orbit = lambert_step(r0, r1, ta0_pun, delta_ta, cb);
		a = orbit.a;
		e = orbit.e;
		double dt = orbit.arg_peri;
		double T = orbit.raan;

		dt += T*num_waiting_orbits;

		data_array2_insert_new(dt_array, vec2(ta0_pun, dt - target_dt));
		data_array2_insert_new(period_array, vec2(ta0_pun, T));

		if(fabs(target_dt-dt) < 1) {
			// print_data_array2(dt_array, "angle", "dt");
			// printf("Iterations: %d\n", i+1);
			success = LAMBERT_SUCCESS;
			break;
		}
	}

	Lambert2 solution = {constr_orbit_from_elements(a, e, 0, 0, 0, 0, cb), pi_norm(ta0_pun), pi_norm(ta0_pun+delta_ta), success};
	return solution;
}

Lambert2Solutions lambert_solve_adv(double r0, double r1, double delta_ta, double target_dt, int min_waiting_orbits, int max_waiting_orbits, bool check_left_branch, bool check_right_branch, bool check_prograde, bool check_retrograde, Body *cb) {
	int max_num_solutions = max_waiting_orbits-min_waiting_orbits+1;
	if(check_left_branch && check_right_branch) max_num_solutions *= 2;
	if(check_prograde && check_retrograde) max_num_solutions *= 2;

	Lambert2Solutions solutions = {
		.num_solutions = 0,
		.solutions = malloc(sizeof(Lambert2Solution) * max_num_solutions),
	};

	DataArray2 *dt_array = data_array2_create();
	DataArray2 *period_array = data_array2_create();

	for(int c = 0; c <= 1; c++) {
		if(c==0 && !check_prograde) continue;
		if(c==1) {
			if(!check_retrograde) break;
			// printf("Delta_ta = %f     ", rad2deg(delta_ta));
			delta_ta = 2*M_PI-delta_ta;
			// printf("RG Delta_ta = %f\n", rad2deg(delta_ta));
		}

		Vector2 limit_ta = departure_true_anomaly_at_max_dt2(r0, r1, delta_ta);
		double min_ta0 = r0 > r1 ? limit_ta.x : limit_ta.y;
		double max_ta0 = r0 > r1 ? limit_ta.y : limit_ta.x;

		if(min_ta0 > max_ta0) min_ta0 -= 2*M_PI;

		data_array2_insert_new(dt_array, vec2(min_ta0, r1/r0 > 1 ? -target_dt : 1e100));
		data_array2_insert_new(dt_array, vec2(max_ta0, r1/r0 > 1 ? 1e100 : -target_dt));
		data_array2_insert_new(period_array, vec2(min_ta0, 1e100));
		data_array2_insert_new(period_array, vec2(max_ta0, 1e100));

		for(int i = min_waiting_orbits; i <= max_waiting_orbits; i++) {
			if(i > 0) {
				Vector2 *dt_data = data_array2_get_data(dt_array);
				Vector2 *T_data = data_array2_get_data(period_array);
				for(int j = 0; j < data_array2_size(dt_array); j++) dt_data[j].y += T_data[j].y;
			}

			if(check_left_branch || i == 0) {
				Lambert2 lambert2 = lambert2_(dt_array, period_array, r0, r1, delta_ta, i, target_dt, true, cb);

				if(lambert2.success == LAMBERT_SUCCESS) {
					if(c==1) lambert2.orbit.i = M_PI;
					// printf("true_anomaly0: %f\n", rad2deg(lambert2.true_anomaly0));
					solutions.solutions[solutions.num_solutions++] = (Lambert2Solution){
						.orbit = lambert2.orbit,
						.num_waiting_orbits = i,
						.true_anomaly0 = lambert2.true_anomaly0,
						.true_anomaly1 = lambert2.true_anomaly1,
						.left_branch = true,
						.prograde = c==0
					};
				} else break;
			}

			if(check_right_branch && i > 0) {
				Lambert2 lambert2 = lambert2_(dt_array, period_array, r0, r1, delta_ta, i, target_dt, false, cb);

				if(lambert2.success == LAMBERT_SUCCESS) {
					if(c==1) lambert2.orbit.i = M_PI;
					solutions.solutions[solutions.num_solutions++] = (Lambert2Solution){
						.orbit = lambert2.orbit,
						.num_waiting_orbits = i,
						.true_anomaly0 = lambert2.true_anomaly0,
						.true_anomaly1 = lambert2.true_anomaly1,
						.left_branch = false,
						.prograde = c==0
					};
				} else break;
			}
		}
		data_array2_clear(dt_array);
		data_array2_clear(period_array);
	}

	data_array2_free(dt_array);
	data_array2_free(period_array);
	return solutions;
}

Lambert3Solution convert_lambert2_lambert3(Lambert2Solution lam_sol, Vector3 r0, double r0_mag, Vector3 r1, double r1_mag) {
	double ta0 = lam_sol.true_anomaly0;
	double ta1 = lam_sol.true_anomaly1;
	Orbit orbit = lam_sol.orbit;
	double a = orbit.a;
	double e = orbit.e;
	bool prograde = orbit.i < M_PI/2;

	Vector3 h = norm_vec3(cross_vec3(r0, r1));
	if(h.z < 0 == prograde) h = scale_vec3(h, -1);
	double incl = acos(h.z);

	Vector3 n = norm_vec3(vec3(-h.y, h.x, 0));
	double raan = angle_vec3_vec3(vec3(1,0,0), n);
	if(n.y < 0) raan = 2*M_PI-raan;

	Vector3 periapsis_dir = rotate_vector_around_axis(scale_vec3(r0, 1/r0_mag), h, -ta0);
	// print_vec3(periapsis_dir);

	double arg_peri = angle_vec3_vec3(periapsis_dir, n);
	if(cross_vec3(n, periapsis_dir).z < 0 == prograde) arg_peri = 2*M_PI-arg_peri;

	double fpa0 = calc_orbit_flight_path_angle(e, ta0);
	double fpa1 = calc_orbit_flight_path_angle(e, ta1);

	double v0_mag = calc_orbital_speed(orbit, r0_mag);
	double v1_mag = calc_orbital_speed(orbit, r1_mag);

	Vector2 v0_2d = calc_vel_vec2(r0_mag, v0_mag, ta0, fpa0);
	Vector2 v1_2d = calc_vel_vec2(r1_mag, v1_mag, ta1, fpa1);

	// printf("ta0: %f,  fpa0: %f,  i:  %f,  RAAN:  %f,   Arg_Peri: %f\n", rad2deg(ta0), rad2deg(fpa0), rad2deg(incl), rad2deg(raan), rad2deg(arg_peri));

	Vector3 v0 = heliocentric_rot(v0_2d, raan, arg_peri, incl);
	Vector3 v1 = heliocentric_rot(v1_2d, raan, arg_peri, incl);

	orbit.i = incl;
	orbit.raan = raan;
	orbit.arg_peri = arg_peri;
	orbit.ta = lam_sol.true_anomaly0;


	return (Lambert3Solution) {r0, v0, r1, v1, orbit, lam_sol.num_waiting_orbits, lam_sol.left_branch, lam_sol.prograde};
}

Lambert3Solutions calc_lambert3_adv(Vector3 r0, Vector3 r1, double target_dt, Body *cb, int min_waiting_orbits, int max_waiting_orbits, bool check_left_branch, bool check_right_branch, bool check_prograde, bool check_retrograde) {
	double r0_mag = mag_vec3(r0);
	double r1_mag = mag_vec3(r1);
	double delta_ta = angle_vec3_vec3(r0, r1);
	if (cross_vec3(r0, r1).z < 0) delta_ta = 2 * M_PI - delta_ta;

	Lambert2Solutions solution2d = lambert_solve_adv(r0_mag, r1_mag, delta_ta, target_dt, min_waiting_orbits, max_waiting_orbits, check_left_branch, check_right_branch, check_prograde, check_retrograde, cb);

	if(solution2d.num_solutions == 0) {
		free(solution2d.solutions);
		return (Lambert3Solutions) {.solutions = NULL, .num_solutions = 0};
	}

	Lambert3Solutions solutions3d = {
		.solutions = malloc(sizeof(Lambert3Solution) * solution2d.num_solutions),
		.num_solutions = solution2d.num_solutions
	};
	for(int i = 0; i < solution2d.num_solutions; i++) {
		solutions3d.solutions[i] = convert_lambert2_lambert3(solution2d.solutions[i], r0, r0_mag, r1, r1_mag);
	}

	free(solution2d.solutions);

	return solutions3d;
}


double find_local_body_inertial_conj_opp(Vector3 r0_p, Body *body, double T0, double dt_guess, double min_dt, double max_dt, bool prograde, bool conj) {
	double T1 = T0 + dt_guess/86400;
	OSV osv_arr = body->orbit.cb->system->prop_method == ORB_ELEMENTS ?
			   osv_from_elements(body->orbit, T1) :
			   osv_from_ephem(body->ephem, body->num_ephems, T1, body->orbit.cb);
	Vector3 r1_p = vec3(osv_arr.r.x, osv_arr.r.y, 0.0);

	double dta_conj = angle_vec3_vec3(r0_p, r1_p);
	if(cross_vec3(r0_p, r1_p).z > 0 == prograde) dta_conj = 2*M_PI-dta_conj;
	double dta;
	if(conj) dta = dta_conj;
	else dta = dta_conj > M_PI ? dta_conj-M_PI : dta_conj+M_PI;

	Orbit arr0 = constr_orbit_from_osv(osv_arr.r, osv_arr.v, body->orbit.cb);
	double period_arr0 = calc_orbital_period(arr0);
	double tpe_arr0 = calc_orbit_time_since_periapsis(arr0);

	Orbit arr_opp = arr0; arr_opp.ta = pi_norm(arr_opp.ta+dta);
	double dt = calc_orbit_time_since_periapsis(arr_opp)-tpe_arr0+dt_guess;
	while(dt > max_dt) dt -= period_arr0;
	while(dt < min_dt) dt += period_arr0;

	if(dt > max_dt) printf("!!! INERTIAL OPPOSITION CALCULATION ERROR !!!\n");

	return dt;
}

DataArray1 * get_body_inertial_opp_and_conj(Vector3 r0, Body *body, double T0, double min_dt, double max_dt) {
	Vector3 r0_p = vec3(r0.x, r0.y, 0.0);

	OSV osv_arr0 = body->orbit.cb->system->prop_method == ORB_ELEMENTS ?
				   osv_from_elements(body->orbit, T0) :
				   osv_from_ephem(body->ephem, body->num_ephems, T0, body->orbit.cb);
	bool prograde = cross_vec3(osv_arr0.r, osv_arr0.v).z > 0;
	Vector3 r1_p = vec3(osv_arr0.r.x, osv_arr0.r.y, 0.0);

	double dta_conj = angle_vec3_vec3(r0_p, r1_p);
	if(cross_vec3(r0_p, r1_p).z > 0 == prograde) dta_conj = 2*M_PI-dta_conj;
	double dta_opp = dta_conj > M_PI ? dta_conj-M_PI : dta_conj+M_PI;

	Orbit arr0 = constr_orbit_from_osv(osv_arr0.r, osv_arr0.v, body->orbit.cb);
	double period_arr0 = calc_orbital_period(arr0);
	double tpe_arr0 = calc_orbit_time_since_periapsis(arr0);

	Orbit arr_conj = arr0; arr_conj.ta = pi_norm(arr_conj.ta+dta_conj);
	Orbit arr_opp = arr0; arr_opp.ta = pi_norm(arr_opp.ta+dta_opp);
	double dt_conj = calc_orbit_time_since_periapsis(arr_conj)-tpe_arr0-period_arr0;
	double dt_opp = calc_orbit_time_since_periapsis(arr_opp)-tpe_arr0-period_arr0;

	// have the first conjunction definitely before min_dt
	while(dt_conj > min_dt-1.5*period_arr0) dt_conj -= period_arr0;
	while(dt_opp > dt_conj) dt_opp -= period_arr0;
	while(dt_conj < min_dt-1.5*period_arr0) dt_conj += period_arr0;
	while(dt_opp < dt_conj) dt_opp += period_arr0;

	DataArray1 *conj_opp_array = data_array1_create();

	while(dt_conj <= max_dt+period_arr0*2 && dt_opp <= max_dt+period_arr0*2) {
		dt_conj = find_local_body_inertial_conj_opp(r0_p, body, T0, dt_conj, dt_conj-period_arr0/4, dt_conj+period_arr0/4, prograde, true);
		dt_opp = find_local_body_inertial_conj_opp(r0_p, body, T0, dt_opp, dt_opp-period_arr0/4, dt_opp+period_arr0/4, prograde, false);

		data_array1_append_new(conj_opp_array, dt_conj);
		data_array1_append_new(conj_opp_array, dt_opp);

		if(dt_conj > max_dt || dt_opp > max_dt) break;

		dt_conj += period_arr0;
		dt_opp += period_arr0;
	}

	while(data_array1_get(conj_opp_array, 2) < min_dt) {
		data_array1_remove_at_idx(conj_opp_array, 0);
		data_array1_remove_at_idx(conj_opp_array, 0);
	}

	return conj_opp_array;
}

int find_viable_flybys_direct_transfer(struct ItinStep **new_steps, struct ItinStep *tf, OSV osv_dep, Body *next_body, double t0, double min_dt, double max_dt) {
	int counter = 0;
	double dt = min_dt;
	double vinf = mag_vec3(subtract_vec3(tf->v_arr, tf->v_body));
	CelestSystem *system = next_body->orbit.cb->system;

	DataArray2 *data = data_array2_create();

	int right_side = 0;
	for(int i = 0; i < 100; i++) {
		double t1 = t0 + dt;

		OSV osv_arr = system->prop_method == ORB_ELEMENTS ?
				osv_from_elements(next_body->orbit, t1/86400) :
				osv_from_ephem(next_body->ephem, next_body->num_ephems, t1/86400, system->cb);

		// Lambert3Solutions new_transfers = calc_lambert3_adv(osv_dep.r, osv_arr.r, dt, system->cb, 0, 0, true, false, true, false);
		// if(new_transfers.num_solutions == 0) return counter;
		// Lambert3Solution new_transfer = new_transfers.solutions[0];
		Lambert3 lam3_sol = calc_lambert3(osv_dep.r, osv_arr.r, dt, system->cb);
		Vector3 v_dep = subtract_vec3(lam3_sol.v0, tf->v_body);
		double diff_vinf = mag_vec3(v_dep) - vinf;

		if(fabs(diff_vinf) < 1) {
			// if(get_flyby_periapsis(tf->v_arr, new_transfer.v0, tf->v_body, tf->body) > altatmo2radius(tf->body, 10e3)) {	// +10e3 to avoid precision errors when checking for fly-by viability later on

				new_steps[counter] = (struct ItinStep*) malloc(sizeof(struct ItinStep));
				new_steps[counter]->body = next_body;
				new_steps[counter]->date = t1/86400;
				new_steps[counter]->r = osv_arr.r;
				new_steps[counter]->v_dep = lam3_sol.v0;
				new_steps[counter]->v_arr = lam3_sol.v1;
				new_steps[counter]->v_body = osv_arr.v;
				new_steps[counter]->num_next_nodes = 0;
				new_steps[counter]->prev = tf;
				new_steps[counter]->next = NULL;
				counter++;
			// }

			if(right_side) break;
			right_side = 1;
		}


		data_array2_insert_new(data, vec2(dt, diff_vinf));

		if(!can_be_negative_monot_deriv(data)) break;
		if(i == 0) dt = max_dt;
		else dt = root_finder_single_minimum_func_next_x(data, !right_side, 0.1, 1e-6);
		if(isnan(dt) || isinf(dt)) {
			if(right_side) break;
			right_side = 1;
			dt = root_finder_single_minimum_func_next_x(data, !right_side, 0.1, 1e-6);
			if(isnan(dt) || isinf(dt)) break;
		}
	}

	data_array2_free(data);

	return counter;
}

bool insert_viable_flybys_waiting_orbits_point(struct ItinStep *tf, OSV osv_dep, Body *next_body, double t0, double dt, double vinf, int waiting_orbits, DataArray2 *dvdiff_left, DataArray2 *dvdiff_right, DataArray2 *sma_left, DataArray2 *sma_right) {
	CelestSystem *system = next_body->orbit.cb->system;
	double t1 = t0 + dt;

	OSV osv_arr = system->prop_method == ORB_ELEMENTS ?
			osv_from_elements(next_body->orbit, t1/86400) :
			osv_from_ephem(next_body->ephem, next_body->num_ephems, t1/86400, system->cb);

	Lambert3Solutions new_transfers = calc_lambert3_adv(osv_dep.r, osv_arr.r, dt, system->cb, waiting_orbits, waiting_orbits, true, true, true, false);
	if(new_transfers.num_solutions == 0) return false;

	Lambert3Solution left_transfer = new_transfers.solutions[0];
	Lambert3Solution right_transfer = new_transfers.solutions[1];

	Vector3 v_dep_left = subtract_vec3(left_transfer.v0, tf->v_body);
	Vector3 v_dep_right = subtract_vec3(right_transfer.v0, tf->v_body);
	double diff_vinf_left = mag_vec3(v_dep_left) - vinf;
	double diff_vinf_right = mag_vec3(v_dep_right) - vinf;
	free(new_transfers.solutions);
	data_array2_insert_new(dvdiff_left, vec2(dt/86400, diff_vinf_left));
	data_array2_insert_new(dvdiff_right, vec2(dt/86400, diff_vinf_right));
	if(sma_left)
		data_array2_insert_new(sma_left, vec2(dt/86400, left_transfer.orbit.a*1e-7));
	if(sma_right)
		data_array2_insert_new(sma_right, vec2(dt/86400, right_transfer.orbit.a*1e-7));

	return true;
}

double find_viable_flybys_waiting_orbits_branch_edge(struct ItinStep *tf, OSV osv_dep, Body *next_body, double t0, double min_dt, double max_dt, bool left_branch, double vinf, int waiting_orbits, DataArray2 *dvdiff_left, DataArray2 *dvdiff_right, DataArray2 *sma_left, DataArray2 *sma_right) {
	double dt_diff = max_dt-min_dt;
	double min_dt_diff = dt_diff*1e-3;
	while(dt_diff > min_dt_diff) {
		double dt = (min_dt+max_dt)/2;
		bool valid = insert_viable_flybys_waiting_orbits_point(tf, osv_dep, next_body, t0, dt, vinf, waiting_orbits, dvdiff_left, dvdiff_right, sma_left, sma_right);

		if(valid == left_branch) min_dt = dt;
		else max_dt = dt;

		dt_diff = max_dt-min_dt;
	}

	return left_branch ? min_dt : max_dt;
}



int find_branch_viable_flybys_waiting_orbits(struct ItinStep **new_steps, struct ItinStep *tf, OSV osv_dep, Body *next_body, double t0, double vinf, int waiting_orbits, DataArray2 *dvdiff_left, DataArray2 *dvdiff_right, int counter) {
	double min_dt = data_array2_get(dvdiff_left, 0).x;
	double max_dt = data_array2_get(dvdiff_left, -1).x;

	double dt_diff = max_dt-min_dt;

	insert_viable_flybys_waiting_orbits_point(tf, osv_dep, next_body, t0, min_dt+dt_diff*1e-4, vinf, waiting_orbits, dvdiff_left, dvdiff_right, NULL, NULL);
	insert_viable_flybys_waiting_orbits_point(tf, osv_dep, next_body, t0, max_dt-dt_diff*1e-4, vinf, waiting_orbits, dvdiff_left, dvdiff_right, NULL, NULL);

	double dt = min_dt;
	CelestSystem *system = next_body->orbit.cb->system;

	int p = 0;

	for(int c = 0; c < 4; c++) {
		bool lambert_left = c < 2;
		bool root_left = c%2 == 0;

		for(int i = 0; i < 100; i++) {
			p++;
			DataArray2 *data = lambert_left ? dvdiff_left : dvdiff_right;
			if(!can_be_negative_monot_deriv(data)) break;
			dt = root_finder_single_minimum_func_next_x(data, root_left, 0.1, 1e-6)*86400;
			if(isnan(dt) || isinf(dt)) break;

			double t1 = t0 + dt;

			OSV osv_arr = system->prop_method == ORB_ELEMENTS ?
					osv_from_elements(next_body->orbit, t1/86400) :
					osv_from_ephem(next_body->ephem, next_body->num_ephems, t1/86400, system->cb);

			Lambert3Solutions new_transfers = calc_lambert3_adv(osv_dep.r, osv_arr.r, dt, system->cb, waiting_orbits, waiting_orbits, true, true, true, false);
			if(new_transfers.num_solutions == 0) break;
			Lambert3Solution left_transfer = new_transfers.solutions[0];
			Lambert3Solution right_transfer = new_transfers.solutions[1];

			Vector3 v_dep_left = subtract_vec3(left_transfer.v0, tf->v_body);
			Vector3 v_dep_right = subtract_vec3(right_transfer.v0, tf->v_body);
			double diff_vinf_left = mag_vec3(v_dep_left) - vinf;
			double diff_vinf_right = mag_vec3(v_dep_right) - vinf;
			free(new_transfers.solutions);

			if(fabs(lambert_left ? diff_vinf_left : diff_vinf_right) < 1) {
				// if(get_flyby_periapsis(tf->v_arr, new_transfer.v0, tf->v_body, tf->body) > altatmo2radius(tf->body, 10e3)) {	// +10e3 to avoid precision errors when checking for fly-by viability later on

				new_steps[counter] = (struct ItinStep*) malloc(sizeof(struct ItinStep));
				new_steps[counter]->body = next_body;
				new_steps[counter]->date = t1/86400;
				new_steps[counter]->r = osv_arr.r;
				new_steps[counter]->v_dep = lambert_left ? left_transfer.v0 : right_transfer.v0;
				new_steps[counter]->v_arr = lambert_left ? left_transfer.v1 : right_transfer.v1;
				new_steps[counter]->v_body = osv_arr.v;
				new_steps[counter]->num_next_nodes = 0;
				new_steps[counter]->prev = tf;
				new_steps[counter]->next = NULL;
				counter++;
				// }

				data_array2_insert_new(dvdiff_left, vec2(dt/86400, diff_vinf_left));
				data_array2_insert_new(dvdiff_right, vec2(dt/86400, diff_vinf_right));
				break;
			}

			data_array2_insert_new(dvdiff_left, vec2(dt/86400, diff_vinf_left));
			data_array2_insert_new(dvdiff_right, vec2(dt/86400, diff_vinf_right));
		}
	}

	return counter;
}


int find_section_viable_flybys_waiting_orbits(struct ItinStep **new_steps, struct ItinStep *tf, OSV osv_dep, Body *next_body, double t0, double min_dt, double max_dt, double vinf, int waiting_orbits, DataArray2 *dvdiff_left, DataArray2 *dvdiff_right) {
	int counter = 0;
	double dt_diff = max_dt-min_dt;

	insert_viable_flybys_waiting_orbits_point(tf, osv_dep, next_body, t0, min_dt+dt_diff*1e-4, vinf, waiting_orbits, dvdiff_left, dvdiff_right, NULL, NULL);
	insert_viable_flybys_waiting_orbits_point(tf, osv_dep, next_body, t0, max_dt-dt_diff*1e-4, vinf, waiting_orbits, dvdiff_left, dvdiff_right, NULL, NULL);


	double dt = min_dt;
	CelestSystem *system = next_body->orbit.cb->system;

	int p = 0;

	for(int c = 0; c < 4; c++) {
		bool lambert_left = c < 2;
		bool root_left = c%2 == 0;

		for(int i = 0; i < 100; i++) {
			p++;
			DataArray2 *data = lambert_left ? dvdiff_left : dvdiff_right;
			if(!can_be_negative_monot_deriv(data)) break;
			dt = root_finder_single_minimum_func_next_x(data, root_left, 0.1, 1e-6)*86400;
			if(isnan(dt) || isinf(dt)) break;

			double t1 = t0 + dt;

			OSV osv_arr = system->prop_method == ORB_ELEMENTS ?
					osv_from_elements(next_body->orbit, t1/86400) :
					osv_from_ephem(next_body->ephem, next_body->num_ephems, t1/86400, system->cb);

			Lambert3Solutions new_transfers = calc_lambert3_adv(osv_dep.r, osv_arr.r, dt, system->cb, waiting_orbits, waiting_orbits, true, true, true, false);

			if(new_transfers.num_solutions == 0) {
				data_array2_insert_new(dvdiff_left, vec2(dt/86400, NAN));
				data_array2_insert_new(dvdiff_right, vec2(dt/86400, NAN));

				int left_last_idx = -1, right_first_idx = -1;
				for(int j = 1; j < data_array2_size(dvdiff_left); j++) {
					if(isnan(data_array2_get(dvdiff_left, j).y) && left_last_idx < 0) left_last_idx = j-1;
					if(isnan(data_array2_get(dvdiff_left, j-1).y)) right_first_idx = j;
				}

				DataArray2 *dvdiff_left_branchleft = data_array2_slice(dvdiff_left, 0, left_last_idx);
				DataArray2 *dvdiff_left_branchright = data_array2_slice(dvdiff_left, right_first_idx, -1);
				DataArray2 *dvdiff_right_branchleft = data_array2_slice(dvdiff_right, 0, left_last_idx);
				DataArray2 *dvdiff_right_branchright = data_array2_slice(dvdiff_right, right_first_idx, -1);

				find_viable_flybys_waiting_orbits_branch_edge(tf, osv_dep, next_body, t0, data_array2_get(dvdiff_left_branchleft, -1).x*86400, dt, true, vinf, waiting_orbits, dvdiff_left_branchleft, dvdiff_right_branchleft, NULL, NULL);
				find_viable_flybys_waiting_orbits_branch_edge(tf, osv_dep, next_body, t0, dt, data_array2_get(dvdiff_left_branchright, 0).x*86400, false, vinf, waiting_orbits, dvdiff_left_branchright, dvdiff_right_branchright, NULL, NULL);

				int counter_left = find_branch_viable_flybys_waiting_orbits(new_steps, tf, osv_dep, next_body, t0, vinf, waiting_orbits, dvdiff_left_branchleft, dvdiff_right_branchleft, 0);
				counter = find_branch_viable_flybys_waiting_orbits(new_steps, tf, osv_dep, next_body, t0, vinf, waiting_orbits, dvdiff_left_branchright, dvdiff_right_branchright, counter_left);

				free(dvdiff_left);
				free(dvdiff_right);
				dvdiff_left = data_array2_concat(dvdiff_left_branchleft, dvdiff_left_branchright, true);
				dvdiff_right = data_array2_concat(dvdiff_right_branchleft, dvdiff_right_branchright, true);
				return counter;
			}

			Lambert3Solution left_transfer = new_transfers.solutions[0];
			Lambert3Solution right_transfer = new_transfers.solutions[1];

			Vector3 v_dep_left = subtract_vec3(left_transfer.v0, tf->v_body);
			Vector3 v_dep_right = subtract_vec3(right_transfer.v0, tf->v_body);
			double diff_vinf_left = mag_vec3(v_dep_left) - vinf;
			double diff_vinf_right = mag_vec3(v_dep_right) - vinf;
			free(new_transfers.solutions);

			if(fabs(lambert_left ? diff_vinf_left : diff_vinf_right) < 1) {
				// if(get_flyby_periapsis(tf->v_arr, new_transfer.v0, tf->v_body, tf->body) > altatmo2radius(tf->body, 10e3)) {	// +10e3 to avoid precision errors when checking for fly-by viability later on

				new_steps[counter] = (struct ItinStep*) malloc(sizeof(struct ItinStep));
				new_steps[counter]->body = next_body;
				new_steps[counter]->date = t1/86400;
				new_steps[counter]->r = osv_arr.r;
				new_steps[counter]->v_dep = lambert_left ? left_transfer.v0 : right_transfer.v0;
				new_steps[counter]->v_arr = lambert_left ? left_transfer.v1 : right_transfer.v1;
				new_steps[counter]->v_body = osv_arr.v;
				new_steps[counter]->num_next_nodes = 0;
				new_steps[counter]->prev = tf;
				new_steps[counter]->next = NULL;
				counter++;
				// }

				data_array2_insert_new(dvdiff_left, vec2(dt/86400, diff_vinf_left));
				data_array2_insert_new(dvdiff_right, vec2(dt/86400, diff_vinf_right));
				break;
			}

			data_array2_insert_new(dvdiff_left, vec2(dt/86400, diff_vinf_left));
			data_array2_insert_new(dvdiff_right, vec2(dt/86400, diff_vinf_right));
		}
	}

	return counter;
}



int find_viable_flybys_waiting_orbits(struct ItinStep **new_steps, struct ItinStep *tf, OSV osv_dep, Body *next_body, double t0, double min_dt, double max_dt, int waiting_orbits) {
	int counter = 0;
	double dt_diff = max_dt-min_dt;
	// make sure to be on correct side of opp and conj
	min_dt += dt_diff*1e-3;
	max_dt -= dt_diff*1e-3;
	double vinf = mag_vec3(subtract_vec3(tf->v_arr, tf->v_body));

	DataArray2 *dvdiff_left = data_array2_create();
	DataArray2 *dvdiff_right = data_array2_create();
	DataArray2 *sma_left = data_array2_create();
	DataArray2 *sma_right = data_array2_create();

	bool has_left_branch = insert_viable_flybys_waiting_orbits_point(tf, osv_dep, next_body, t0, min_dt, vinf, waiting_orbits, dvdiff_left, dvdiff_right, sma_left, sma_right);
	bool has_right_branch = insert_viable_flybys_waiting_orbits_point(tf, osv_dep, next_body, t0, max_dt, vinf, waiting_orbits, dvdiff_left, dvdiff_right, sma_left, sma_right);

	if(!has_left_branch && !has_right_branch) {
		data_array2_free(dvdiff_left);
		data_array2_free(dvdiff_right);
		data_array2_free(sma_left);
		data_array2_free(sma_right);
		return 0;
	}

	if(has_left_branch != has_right_branch) {
		find_viable_flybys_waiting_orbits_branch_edge(tf, osv_dep, next_body, t0, min_dt, max_dt, has_left_branch, vinf, waiting_orbits, dvdiff_left, dvdiff_right, sma_left, sma_right);
		counter = find_branch_viable_flybys_waiting_orbits(new_steps, tf, osv_dep, next_body, t0, vinf, waiting_orbits, dvdiff_left, dvdiff_right, 0);
	} else {
		counter = find_section_viable_flybys_waiting_orbits(new_steps, tf, osv_dep, next_body, t0, min_dt, max_dt, vinf, waiting_orbits, dvdiff_left, dvdiff_right);
	}

	if(counter > 0) {
		if(tf->num_next_nodes == 0) tf->next = (struct ItinStep **) malloc(counter * sizeof(struct ItinStep *));
		else {
			struct ItinStep ** new_next = realloc(tf->next, (counter+tf->num_next_nodes) * sizeof(struct ItinStep *));
			if(new_next == NULL) {
				printf("\nERROR WHILE REALLOCATING ITINERARIES DURING TRANSFER CALCULATION!!!\n");
				return 0;
			}
			tf->next = new_next;
		}
		for(int i = 0; i < counter; i++) tf->next[tf->num_next_nodes++] = new_steps[i];
	}
	return counter;
}

void find_viable_flybys_adv(struct ItinStep *tf, Body *next_body, double T0, double min_dt, double max_dt, int min_waiting_orbits, int max_waiting_orbits, bool check_left_branch, bool check_right_branch, bool check_prograde, bool check_retrograde) {
	OSV osv_dep = {tf->r, tf->v_body};
	CelestSystem *system = next_body->orbit.cb->system;
	OSV osv_arr0 = system->prop_method == ORB_ELEMENTS ?
				   osv_from_elements(next_body->orbit, tf->date) :
				   osv_from_ephem(next_body->ephem, next_body->num_ephems, tf->date, system->cb);
	double next_conjunction_dt, next_opposition_dt;
	calc_time_to_next_conjunction_and_opposition(osv_dep.r, osv_arr0, system->cb, &next_conjunction_dt, &next_opposition_dt);

	DataArray1 *conj_opp_arr = get_body_inertial_opp_and_conj(osv_dep.r, next_body, T0, min_dt, max_dt);

	int max_number_new_steps = 100;
	struct ItinStep *all_new_steps[max_number_new_steps];
	int counter = 0;

	for(int i = 0; i < data_array1_size(conj_opp_arr)-1 && counter < max_number_new_steps; i++) {
		double dt0 = data_array1_get(conj_opp_arr, i);
		double dt1 = data_array1_get(conj_opp_arr, i+1);

		if(dt1 < min_dt) continue;
		if(dt0 > max_dt) break;
		if(dt0 < min_dt) dt0 = min_dt;
		if(dt1 > max_dt) dt1 = max_dt;

		for(int wo = min_waiting_orbits; wo <= max_waiting_orbits; wo++) {
			struct ItinStep *new_steps[8];
			int num_new_steps = 0;

			if(wo == 0) num_new_steps = find_viable_flybys_direct_transfer(new_steps, tf, osv_dep, next_body, T0*86400, dt0, dt1);
			else num_new_steps = find_viable_flybys_waiting_orbits(new_steps, tf, osv_dep, next_body, T0*86400, dt0, dt1, wo);

			for(int j = 0; j < num_new_steps; j++) {
				if(counter < max_number_new_steps) all_new_steps[counter++] = new_steps[j];
				else free(new_steps[j]);
			}
		}
	}

	if(counter > 0) {
		if(tf->num_next_nodes == 0) tf->next = (struct ItinStep **) malloc(counter * sizeof(struct ItinStep *));
		else {
			struct ItinStep ** new_next = realloc(tf->next, (counter+tf->num_next_nodes) * sizeof(struct ItinStep *));
			if(new_next == NULL) {
				printf("\nERROR WHILE REALLOCATING ITINERARIES DURING TRANSFER CALCULATION!!!\n");
				return;
			}
			tf->next = new_next;
		}
		for(int i = 0; i < counter; i++) tf->next[tf->num_next_nodes++] = all_new_steps[i];
	}
}


void find_viable_flybys_adv_(struct ItinStep *tf, CelestSystem *system, Body *next_body, double min_dt, double max_dt, int min_waiting_orbits, int max_waiting_orbits, bool check_left_branch, bool check_right_branch, bool check_prograde, bool check_retrograde) {
	OSV osv_dep = {tf->r, tf->v_body};
	OSV osv_arr0 = system->prop_method == ORB_ELEMENTS ?
				   osv_from_elements(next_body->orbit, tf->date) :
				   osv_from_ephem(next_body->ephem, next_body->num_ephems, tf->date, system->cb);
	double next_conjunction_dt, next_opposition_dt;
	calc_time_to_next_conjunction_and_opposition(osv_dep.r, osv_arr0, system->cb, &next_conjunction_dt, &next_opposition_dt);
	Orbit arr0 = constr_orbit_from_osv(osv_arr0.r, osv_arr0.v, system->cb);
	double period_arr0 = calc_orbital_period(arr0);

	double dt0, dt1;
	bool conjunction_is_left;
	if(next_conjunction_dt < next_opposition_dt) {
		dt0 = next_opposition_dt - period_arr0;
		dt1 = next_conjunction_dt;
		conjunction_is_left = false;
	} else {
		dt0 = next_conjunction_dt - period_arr0;
		dt1 = next_opposition_dt;
		conjunction_is_left = true;
	}

	int num_groups = max_waiting_orbits - min_waiting_orbits + 1;
	if(check_left_branch && check_right_branch) num_groups *= 2;
	if(check_prograde && check_retrograde) num_groups *= 2;

	// x: dt, y: diff_vinf
	DataArray2 **dt_diffvinf = malloc(sizeof(DataArray2 *) * num_groups);
	for(int i = 0; i < num_groups; i++) dt_diffvinf[i] = data_array2_create();
	DataArray2 *data = data_array2_create();

	int max_new_steps = 100;
	struct ItinStep *new_steps[max_new_steps];
	int counter = 0;

	double t0 = tf->date;
	double last_dt, dt, t1, diff_vinf;

	Vector3 v_init = subtract_vec3(tf->v_arr, tf->v_body);


	while(dt0 < max_dt && counter < max_new_steps) {
		bool left_side = true;

		for(int wo = 0; wo < max_waiting_orbits; wo++) {
			for(int i = 0; i < 100; i++) {
				if(i == 0) dt = dt0;
				if(dt < min_dt) dt = min_dt;
				if(dt > max_dt) dt = max_dt;

				t1 = t0 + dt / 86400;

				OSV osv_arr = system->prop_method == ORB_ELEMENTS ?
						osv_from_elements(next_body->orbit, t1) :
						osv_from_ephem(next_body->ephem, next_body->num_ephems, t1, system->cb);

				Lambert3Solutions l3_sols = calc_lambert3_adv(osv_dep.r, osv_arr.r, dt, system->cb, wo, max_waiting_orbits, check_left_branch, check_right_branch, check_prograde, check_retrograde);

				for(int j = 0; j < l3_sols.num_solutions; j++) {
					Lambert3Solution l3_sol = l3_sols.solutions[i];

					Vector3 v_dep = subtract_vec3(l3_sol.v0, tf->v_body);
					diff_vinf = mag_vec3(v_dep) - mag_vec3(v_init);
				}
			}
		}
	}

	while(dt0 < max_dt && counter < max_new_steps) {
		int right_side = 0;	// 0 = left, 1 = right

		for(int i = 0; i < 100; i++) {
			if(i == 0) dt = dt0;
			if(dt < min_dt) dt = min_dt;
			if(dt > max_dt) dt = max_dt;

			t1 = t0 + dt / 86400;

			OSV osv_arr = system->prop_method == ORB_ELEMENTS ?
					osv_from_elements(next_body->orbit, t1) :
					osv_from_ephem(next_body->ephem, next_body->num_ephems, t1, system->cb);

			Lambert3 new_transfer = calc_lambert3(osv_dep.r, osv_arr.r, dt, system->cb);
			Vector3 v_dep = subtract_vec3(new_transfer.v0, tf->v_body);
			diff_vinf = mag_vec3(v_dep) - mag_vec3(v_init);

			if(fabs(diff_vinf) < 1) {
				if(get_flyby_periapsis(tf->v_arr, new_transfer.v0, tf->v_body, tf->body) > altatmo2radius(tf->body, 10e3)) {	// +10e3 to avoid precision errors when checking for fly-by viability later on
					new_steps[counter] = (struct ItinStep*) malloc(sizeof(struct ItinStep));
					new_steps[counter]->body = next_body;
					new_steps[counter]->date = t1;
					new_steps[counter]->r = osv_arr.r;
					new_steps[counter]->v_dep = new_transfer.v0;
					new_steps[counter]->v_arr = new_transfer.v1;
					new_steps[counter]->v_body = osv_arr.v;
					new_steps[counter]->num_next_nodes = 0;
					new_steps[counter]->prev = tf;
					new_steps[counter]->next = NULL;
					counter++;
				}

				if(!right_side) right_side = 1;
				else break;
			}


			data_array2_insert_new(data, vec2(dt, diff_vinf));

			if(!can_be_negative_monot_deriv(data)) break;
			last_dt = dt;
			if(i == 0) dt = dt1;
			else dt = root_finder_monot_deriv_next_x(data, right_side ? 1 : 0);
			if(i > 3 && dt == last_dt) break;	// step size 0 (imprecision)
			if(isnan(dt) || isinf(dt)) break;
		}

		data_array2_clear(data);

		double temp = dt1;
		dt1 = dt0 + period_arr0;
		dt0 = temp;
	}

	data_array2_free(data);

	if(counter > 0) {
		if(tf->num_next_nodes == 0) tf->next = (struct ItinStep **) malloc(counter * sizeof(struct ItinStep *));
		else {
			struct ItinStep ** new_next = realloc(tf->next, (counter+tf->num_next_nodes) * sizeof(struct ItinStep *));
			if(new_next == NULL) {
				printf("\nERROR WHILE REALLOCATING ITINERARIES DURING TRANSFER CALCULATION!!!\n");
				return;
			}
			tf->next = new_next;
		}
		for(int i = 0; i < counter; i++) tf->next[i+tf->num_next_nodes] = new_steps[i];

		tf->num_next_nodes += counter;
	}
}


G_MODULE_EXPORT void on_calc_ir() {
	Body *body0 = get_body_by_name("Earth", ir_system);
	Body *body1 = get_body_by_name("Mars", ir_system);

	char *string;
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindepdate));
	double t0 = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdv));
	double target_vinf = strtod(string, NULL);
	// t0 = convert_date_JD((Datetime){1950, 1, 1, 0, 0, 0, DATE_ISO});
	double target_dt = 500*86400;

	int max_waiting_orbits = 10;
	DataArray2 *arrays[max_waiting_orbits*10];
	for(int i = 0; i < max_waiting_orbits*10; i++) {
		arrays[i] = data_array2_create();
	}

	DataArray2 *eccs = data_array2_create();

	OSV osv0 = osv_from_ephem(body0->ephem, body0->num_ephems, t0, ir_system->cb);
	DataArray1 *conj_opp_arr = get_body_inertial_opp_and_conj(osv0.r, body1, t0, 150*86400, 700*86400);

	for(int i = 0; i < data_array1_size(conj_opp_arr); i++) {
		printf("%f, ", data_array1_get(conj_opp_arr, i)/86400);
	}
	printf("\n");

	for(double c = 150; c < 1700; c+=1) {
		// printf("----------------  %f ---------------\n", c);
		target_dt = c*86400;
		global_t1 = t0 + target_dt/86400;

		OSV osv1 = osv_from_ephem(body1->ephem, body1->num_ephems, global_t1, ir_system->cb);


		Lambert3Solutions l3_sols = calc_lambert3_adv(osv0.r, osv1.r, target_dt, ir_system->cb, 0, 5, true, true, true, false);

		for(int i = 0; i < l3_sols.num_solutions; i++) {
			Lambert3Solution l3_sol = l3_sols.solutions[i];

			// printf("%d  %d  %d\n", l3_sol.num_waiting_orbits, l3_sol.right_branch, l3_sol.prograde);

			OSV osv1_ = propagate_osv_time((OSV) {l3_sol.r0, l3_sol.v0}, ir_system->cb, target_dt);
			// print_vec3(osv1_.r);
			// print_vec3(osv1.r);

			// print_vec3(scale_vec3(subtract_vec3(osv1.r, osv1_.r), 1e-6));

			// struct ItinStep *s = &step[num_orbits++];
			// s->r = l3_sol.r0;
			// s->v_dep = l3_sol.v0;
			// s->date = target_dt/86400;

			double vinf = mag_vec3(subtract_vec3(l3_sol.v0, osv0.v));
			double dv = dv_circ(body0, 6571e3, vinf);
			// printf("dv: %f\n", dv);


			int group_idx = l3_sol.num_waiting_orbits*2 + l3_sol.left_branch-1;
			if(!l3_sol.prograde) group_idx += 20;
			// printf("i: %d,  group_idx: %d,  wo: %d,   left_branch: %d,   prograde: %d,   tdt: %f,    vinf: %f\n", i, group_idx, l3_sol.num_waiting_orbits, l3_sol.left_branch, l3_sol.prograde, target_dt/(86400), vinf);
			data_array2_append_new(arrays[group_idx], vec2(target_dt/86400, vinf));
			data_array2_insert_new(eccs, vec2(target_dt/86400, l3_sol.orbit.a*1e-7));
			// data_array2_insert_new(eccs, vec2(target_dt/86400, l3_sol.orbit.e*1e5));
		}
	}

	clear_coordinate_system(ir_coord_sys0);
	scatter_data2(ir_coord_sys0, arrays[0], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	scatter_data2(ir_coord_sys0, arrays[1], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	scatter_data2(ir_coord_sys0, arrays[2], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	scatter_data2(ir_coord_sys0, arrays[3], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	scatter_data2(ir_coord_sys0, arrays[4], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);

	struct ItinStep *curr_step;
	curr_step = (struct ItinStep*) malloc(sizeof(struct ItinStep));
	curr_step->body = body0;
	curr_step->date = t0;
	curr_step->r = osv0.r;
	curr_step->v_dep = vec3(0,0,0);
	curr_step->v_arr = add_vec3(osv0.v, scale_vec3(norm_vec3(osv0.v), target_vinf));
	curr_step->v_body = osv0.v;
	curr_step->num_next_nodes = 0;
	curr_step->prev = NULL;
	curr_step->next = NULL;

	TimingMeasurements tm_ = init_timing_measurements();

	for(int i = 0; i < 10; i++) {
		find_viable_flybys_adv(curr_step, body1, t0, 50*86400, 1700*86400, 0, i, true, true, true, false);
	}
	for(int i = 0; i < 10; i++) {
		start_time_measurement(&tm_);
		find_viable_flybys_adv(curr_step, body1, t0, 50*86400, 1700*86400, 0, i, true, true, true, false);
		end_time_measurement(&tm_, "I");
	}


	print_timing_measurements(tm_);
	free_timing_measurements(&tm_);


	DataArray2 *matched = data_array2_create();

	for(int i = 0; i < curr_step->num_next_nodes; i++) {
		double dT = curr_step->next[i]->date-t0;
		double vinf = mag_vec3(subtract_vec3(curr_step->next[i]->v_dep, osv0.v));
		data_array2_insert_new(matched, vec2(dT, vinf));
	}
	// scatter_data2(ir_coord_sys0, eccs, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	plot_scatter_data2(ir_coord_sys0, matched, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);

	// for(int i = 0; i < max_waiting_orbits*10; i++) {
	// 	scatter_data2(ir_coord_sys0, arrays[i], CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	// }

	update_ir_system_view();
}


G_MODULE_EXPORT void on_calc_ir____() {
	TimingMeasurements tm = init_timing_measurements();
	char *string;

	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindepdate));
	double min_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdepdate));
	double max_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindur));
	double min_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdur));
	double max_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_tolerance));
	double tolerance = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_numdeps));
	double target_numdeps = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdv));
	double max_depdv = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup0));
	int pcgroup0 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup1));
	int pcgroup1 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup2));
	int pcgroup2 = (int) strtod(string, NULL);

	start_time_measurement(&tm);

	// good transfers Earth-Venus-Mars:
	// Departure (Earth): | 1959-08-23 00:00:00
	// Fly-By 1 (Venus): | 1960-02-05 16:44:38 |  Periapsis: 3944.75km (dur = 166 days)
	// Fly-By 2 (Mars): | 1960-05-21 08:08:34 |  Periapsis: 143.39km (dur = 106 days)
	// Arrival (Earth): | 1960-11-26 18:38:42

	Body *dep_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_depbody))];
	Body *arr_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_arrbody))];
	Body *body_tf = get_body_by_name("Mars", ir_system);

	double dep_periapsis = dep_body->atmo_alt + ir_dep_periapsis;

	SegmentGroup *departure = new_segment_group(dep_body, NULL, ir_system, LAMBERT_BRANCH_LEFT);

	int shift = get_opp_conj_min_shift(dep_body, arr_body, ir_system, min_dep, max_dep, min_dur, max_dur);
	bool group_was_valid = true;

	while(group_was_valid) {
		SegmentGroup *new_group = new_segment_group(dep_body, arr_body, ir_system, LAMBERT_BRANCH_LEFT);
		set_opposition_conjunction_group_boundary2(new_group, shift, min_dep, max_dep, min_dur, max_dur);

		if(data_array2_get_max(new_group->conj_opp_bdr.upper_bdrs[0]).y >= min_dur &&
			data_array2_get_min(new_group->conj_opp_bdr.lower_bdrs[0]).y <= max_dur) {
			append_to_segment_group(departure, new_group);
		} else {
			free_segment_group(new_group);
			group_was_valid = false;
			break;
		}
		shift++;
	}
	printf("Number of Departure Groups: %d\n\n", departure->num_next_groups);

	end_time_measurement(&tm, "Finding first Groups");
	start_time_measurement(&tm);

	for(int i = 0; i < departure->num_next_groups; i++) {
		SegmentGroup *group = departure->next[i];
		group->dv_bdr = calc_dv_boundary(group, min_dep, max_dep, max_dep+max_dur, min_dur, max_dur, dep_periapsis, max_depdv, 1);
		if(group->dv_bdr.num == 0) {
			free_segment_group(group);
			i--;
		} else {
			connect_boundary_ends(&group->dv_bdr);
		}
	}

	end_time_measurement(&tm, "DV Boundary");
	start_time_measurement(&tm);


	for(int i = 0; i < departure->num_next_groups; i++) {
		SegmentGroup *group = departure->next[i];
		Vector2 min = get_boundary_min(group->dv_bdr);
		Vector2 max = get_boundary_max(group->dv_bdr);
		double quad_min_dep = min.x;
		double quad_max_dep = max.x;
		double quad_min_dur = min.y;
		double quad_max_dur = max.y;
		double abs_grad = fabs(group->boundary_gradient);
		double ratio_dur = (quad_max_dep-quad_min_dep)*abs_grad / (quad_max_dur-quad_min_dur);
		double ratio_dep = 1.0/ratio_dur;

		int min_split = (int) log2(ratio_dur > ratio_dep ? ratio_dur : ratio_dep);
		group->min_rf_level = min_split+3;

		if(quad_max_dur-quad_min_dur < (quad_max_dep-quad_min_dep)*abs_grad) {
			quad_max_dur = (quad_max_dep-quad_min_dep)*abs_grad + quad_min_dur;
		} else {
			quad_max_dep = (quad_max_dur-quad_min_dur)/abs_grad + quad_min_dep;
		}
		int max_rf_level_dep = (int) (log2((quad_max_dep-quad_min_dep)/0.001)) + 1;
		int max_rf_level_dur = (int) (log2((quad_max_dur-quad_min_dur)/0.001)) + 1;
		int max_rf_level = max_rf_level_dep > max_rf_level_dur ? max_rf_level_dep : max_rf_level_dur;
		group->max_rf_level = max_rf_level;

		MeshPoint2 *p00 = create_mesh_point(vec2(quad_min_dep, quad_max_dur), NULL, 0);
		MeshPoint2 *p01 = create_mesh_point(vec2(quad_max_dep, quad_max_dur), NULL, 0);
		MeshPoint2 *p10 = create_mesh_point(vec2(quad_min_dep, quad_min_dur), NULL, 0);
		MeshPoint2 *p11 = create_mesh_point(vec2(quad_max_dep, quad_min_dur), NULL, 0);

		group->quad = create_quad_from_four_points(NULL, p00, p01, p10, p11, NULL);

		// split_to_refinement_level(group->quad, NULL, &group->group_bdr, group->min_rf_level, group->min_rf_level+3);
		split_to_refinement_level(group->quad, NULL, group->min_rf_level);
	}


	end_time_measurement(&tm, "Quad Generation and Splitting");
	start_time_measurement(&tm);


	for(int idx = 0; idx < departure->num_next_groups; idx++) {
		SegmentGroup *group = departure->next[idx];
		BoundaryFuncParams bound_func_params = {.soft_bdr = group->dv_bdr, .hard_bdr = group->conj_opp_bdr};
		match_to_boundary(group->quad, &bound_func_params, NULL, group->min_rf_level, group->max_rf_level+5, false);
		printf("Num of Leaves: %d\n", get_quad_leaves(group->quad, NULL));
	}

	end_time_measurement(&tm, "Group Boundary Matching");
	start_time_measurement(&tm);

	for(int idx = 0; idx < departure->num_next_groups; idx++) {
		SegmentGroup *group = departure->next[idx];
		QuadPointPopFunc point_pop_func = {departure_pop_func, group};
		populate_quad_mesh_points(group->quad, &point_pop_func);
	}

	end_time_measurement(&tm, "Populate Quads");
	start_time_measurement(&tm);


	for(int idx = 0; idx < departure->num_next_groups; idx++) {
		SegmentGroup *group = departure->next[idx];

		ErrorFuncParams err_func_params = {
			.max_error = tolerance/2,
			.val_idx = MESH_VAL_ARRVINF
		};
		BoundaryFuncParams bound_func_params = {.soft_bdr = group->dv_bdr};
		QuadBoundsFunc bounds_func = {quad_test_is_in_bounds_function, &bound_func_params};
		QuadErrorFunc error_func = {quad_test_abs_error_function, &err_func_params};
		QuadPointFunc point_func = {departure_point_func, group};

		int num_split_cycles = 0;

		QuadList *quad_list = create_quad_list();
		QuadList *quad_split_list = create_quad_list();

		get_quad_leaves(group->quad, quad_list);

		for(int i = 0; i < 100; i++) {
			num_split_cycles++;
			for(int j = 0; j < quad_list->num; j++) {
				update_quad_error_flag(quad_list->quad[j], &error_func);
				if(is_quad_flag(quad_list->quad[j], QUAD_FLAG_ACC_ERR) && quad_list->quad[j]->rf_level < group->max_rf_level) {
					append_to_quad_list(quad_split_list, quad_list->quad[j]);
					set_quad_flag(quad_list->quad[j], QUAD_FLAG_SPLIT);
				}
			}

			int num_splits = 0;
			clear_quad_list(quad_list);
			for(int j = 0; j < quad_split_list->num; j++) {
				num_splits += split_quad(quad_split_list->quad[j], &point_func, quad_list);
			}
			clear_quad_list(quad_split_list);

			printf("Number of Splits during cycle %d: %d\n", num_split_cycles, num_splits);

			for(int j = 0; j < quad_list->num; j++) {
				Quad *quad = quad_list->quad[j];
				if(!bounds_func.func(quad, bounds_func.params)) {
					remove_from_quad_list_at_idx(quad_list, j);
					free_quad(quad, true);
					j--;
				}
			}
			if(num_splits == 0) break;
		}

		free_quad_list(quad_list);
		free_quad_list(quad_split_list);
		printf("Num Split Cycles: %d\n", num_split_cycles);
		printf("Num of Leaves: %d\n", get_quad_leaves(group->quad, NULL));
	}

	end_time_measurement(&tm, "Divide & Conquer");
	start_time_measurement(&tm);

	for(int idx = 0; idx < departure->num_next_groups; idx++) {
		SegmentGroup *group = departure->next[idx];

		Vector3 quad_min = get_quad_min_values(group->quad, MESH_VAL_ARRDATE);
		Vector3 quad_max = get_quad_max_values(group->quad, MESH_VAL_ARRDATE);

		min_dep = quad_min.z;
		max_dep = quad_max.z;
		min_dur = 90;
		max_dur = 700;

		shift = get_opp_conj_min_shift(arr_body, body_tf, ir_system, min_dep, max_dep, min_dur, max_dur);
		group_was_valid = true;

		while(group_was_valid) {
			SegmentGroup *new_group = new_segment_group(arr_body, body_tf, ir_system, LAMBERT_BRANCH_LEFT);
			// set_opposition_conjunction_group_boundary(new_group, shift, min_dep, max_dep, min_dur, max_dur, true);
			set_opposition_conjunction_group_boundary2(new_group, shift, min_dep, max_dep, min_dur, max_dur);

			if(data_array2_get_max(new_group->conj_opp_bdr.upper_bdrs[0]).y >= min_dur &&
				data_array2_get_min(new_group->conj_opp_bdr.lower_bdrs[0]).y <= max_dur) {
				append_to_segment_group(group, new_group);
			} else {
				free_segment_group(new_group);
				group_was_valid = false;
				break;
			}
			shift++;
		}
		printf("Number of Departure Groups: %d\n\n", group->num_next_groups);
	}

	end_time_measurement(&tm, "Porkchopping Departure Groups");
	start_time_measurement(&tm);

	for(int idx = 0; idx < departure->num_next_groups; idx++) {
		SegmentGroup *group = departure->next[idx];
		Vector3 quad_min = get_quad_min_values(group->quad, MESH_VAL_ARRDATE);
		Vector3 quad_max = get_quad_max_values(group->quad, MESH_VAL_ARRDATE);

		min_dep = quad_min.z;
		max_dep = quad_max.z;
		min_dur = 90;
		max_dur = 700;

		for(int i = 0; i < group->num_next_groups; i++) {
			group->next[i]->vinf_struct_array = calc_min_vinf_line2(group->next[i], min_dep, max_dep, min_dur, max_dur, 1);
		}

	}

	end_time_measurement(&tm, "Vinf Line");

	SegmentGroup *group = departure->next[pcgroup0];
	group->rpe_bdr = calc_vinf_boundary2(departure->next[pcgroup0]->next[pcgroup1]);
	calc_vinf_boundary(group, group->next[pcgroup1], group->quad, group->next[pcgroup1]->vinf_struct_array.vinf_line, 1);

	// attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[pcgroup0]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, TRUE, MESH_VAL_DUR, TRUE);
	// attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[pcgroup0]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, FALSE, MESH_VAL_DUR, TRUE);
	//
	// plot_scatter_boundary(ir_coord_sys0, &departure->next[pcgroup0]->next[pcgroup1]->vinf_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
	// plot_scatter_boundary(ir_coord_sys1, &group->rpe_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
	// // scatter_data2(ir_coord_sys1, inters, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	//
	//
	// // plot_data2(ir_coord_sys0, departure->next[pcgroup0]->next[pcgroup1]->vinf_struct_array.vinf_line, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	//
	// return;
	start_time_measurement(&tm);



	for(int i = pcgroup1; i < pcgroup1+1; i++) {
		SegmentGroup *next_group = group->next[i];
		calc_vinf_boundary(group, next_group, group->quad, next_group->vinf_struct_array.vinf_line, 1);
		// next_group->vinf_bdr = calc_vinf_boundary2(next_group);


		ErrorFuncParams err_func_params = {
			.max_error = 1,
			.val_idx = MESH_VAL_ARRVINF
		};
		BoundaryFuncParams bound_func_params = {.soft_bdr = group->dv_bdr};
		QuadBoundsFunc bounds_func = {quad_test_is_in_bounds_function, &bound_func_params};
		QuadErrorFunc error_func = {quad_test_abs_error_function, &err_func_params};
		QuadPointFunc point_func = {departure_point_func, group};
		int num_split_cycles = 0;

		QuadList *quad_list = create_quad_list();
		QuadList *quad_split_list = create_quad_list();

		double dv_tol = 1;
		bool last_was_0 = false;

		for(int c = 0; c < 30; c++) {
			num_split_cycles++;
			err_func_params.max_error = dv_tol/2;

			if(c == 0 || last_was_0) {
				// for(int j = 0; j < next_group->vinf_bdr.num; j++) {
				// 	find_line_crossed_quads(group->quad, vinf_boundary, quad_list);
				// }
				get_quad_leaves(group->quad, quad_list);
			}
			for(int j = 0; j < quad_list->num; j++) {
				if(!is_quad_crossed_by_boundary(quad_list->quad[j], next_group->vinf_bdr)) {
					remove_from_quad_list_at_idx(quad_list, j);
					j--;
				}
			}

			for(int j = 0; j < quad_list->num; j++) {
				update_quad_error_flag(quad_list->quad[j], &error_func);
				if(is_quad_flag(quad_list->quad[j], QUAD_FLAG_ACC_ERR) && quad_list->quad[j]->rf_level < group->max_rf_level) {
					append_to_quad_list(quad_split_list, quad_list->quad[j]);
					set_quad_flag(quad_list->quad[j], QUAD_FLAG_SPLIT);
				}
			}

			int num_splits = 0;
			clear_quad_list(quad_list);
			for(int j = 0; j < quad_split_list->num; j++) {
				num_splits += split_quad(quad_split_list->quad[j], &point_func, quad_list);
			}
			clear_quad_list(quad_split_list);

			printf("Number of Splits during cycle %d: %d\n", num_split_cycles, num_splits);

			for(int j = 0; j < quad_list->num; j++) {
				Quad *quad_ = quad_list->quad[j];
				if(!bounds_func.func(quad_, bounds_func.params)) {
					remove_from_quad_list_at_idx(quad_list, j);
					free_quad(quad_, true);
					j--;
				}
			}

			if(num_splits == 0) {
				if(last_was_0) break;
				last_was_0 = true;
				free_boundary(&next_group->vinf_bdr);
				next_group->vinf_bdr = create_new_boundary();
				calc_vinf_boundary(group, next_group, group->quad, next_group->vinf_struct_array.vinf_line, 1);
				// next_group->vinf_bdr = calc_vinf_boundary2(next_group);
			} else last_was_0 = false;
		}

		free_quad_list(quad_list);
		free_quad_list(quad_split_list);
		if(group->next[i]->vinf_bdr.num == 0) {
			free_segment_group(group->next[i]);
			i--;
		}
	}
	end_time_measurement(&tm, "vinf_boundary");


	attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[pcgroup0]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, TRUE, MESH_VAL_DUR, TRUE);
	attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[pcgroup0]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, FALSE, MESH_VAL_DUR, TRUE);

	plot_scatter_boundary(ir_coord_sys0, &departure->next[pcgroup0]->next[pcgroup1]->vinf_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
	// plot_scatter_boundary(ir_coord_sys1, ->rpe_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
	// scatter_data2(ir_coord_sys1, inters, CS_AXIS_DATE, CS_AXIS_NUMBER, false);


	// plot_data2(ir_coord_sys0, departure->next[pcgroup0]->next[pcgroup1]->vinf_struct_array.vinf_line, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	print_timing_measurements(tm);
	free_timing_measurements(&tm);
	return;


	start_time_measurement(&tm);

	Boundary new_boundary = combine_boundaries(group->dv_bdr, group->next[pcgroup1]->vinf_bdr);
	group->rpe_bdr = new_boundary;
	end_time_measurement(&tm, "Combine DV Vinf Boundaries");

	start_time_measurement(&tm);

	if(1) {
		ErrorFuncParams err_func_params = {
			.max_error = 0.5
		};
		BoundaryFuncParams bound_func_params = {.soft_bdr = new_boundary};
		QuadBoundsFunc bounds_func = {quad_test_is_in_bounds_function, &bound_func_params};
		QuadErrorFunc error_func = {quad_test_vinf_arr, &err_func_params};
		QuadPointFunc point_func = {departure_point_func, group};

		int num_split_cycles = 0;

		QuadList *quad_list = create_quad_list();
		QuadList *quad_split_list = create_quad_list();

		get_quad_leaves(group->quad, quad_list);

		for(int i = 0; i < 100; i++) {
			num_split_cycles++;
			for(int j = 0; j < quad_list->num; j++) {
				update_quad_error_flag(quad_list->quad[j], &error_func);
				if(is_quad_flag(quad_list->quad[j], QUAD_FLAG_ACC_ERR) && quad_list->quad[j]->rf_level < group->max_rf_level) {
					append_to_quad_list(quad_split_list, quad_list->quad[j]);
					set_quad_flag(quad_list->quad[j], QUAD_FLAG_SPLIT);
				}
			}

			int num_splits = 0;
			clear_quad_list(quad_list);
			for(int j = 0; j < quad_split_list->num; j++) {
				num_splits += split_quad(quad_split_list->quad[j], &point_func, quad_list);
			}
			clear_quad_list(quad_split_list);

			printf("Number of Splits during cycle %d: %d\n", num_split_cycles, num_splits);

			for(int j = 0; j < quad_list->num; j++) {
				Quad *quad = quad_list->quad[j];
				if(!bounds_func.func(quad, bounds_func.params)) {
					remove_from_quad_list_at_idx(quad_list, j);
					j--;
				}
			}
			if(num_splits == 0) break;
		}

		free_quad_list(quad_list);
		free_quad_list(quad_split_list);
		printf("Num Split Cycles: %d\n", num_split_cycles);
		printf("Num of Leaves: %d\n", get_quad_leaves(group->quad, NULL));
	}
	end_time_measurement(&tm, "Refining previous step inside dv vinf bdr");





	// attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[pcgroup0]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, TRUE, MESH_VAL_DUR, TRUE);
	// attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[0]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, TRUE, MESH_VAL_ARRVINF, TRUE);
	// attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[1]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, TRUE, MESH_VAL_ARRVINF, FALSE);
	clear_coordinate_system(ir_coord_sys0);
	clear_coordinate_system(ir_coord_sys1);
	attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[pcgroup0]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true, 0, false);
	attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[pcgroup0]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false, MESH_VAL_ARRVINF, false);
	plot_boundary(ir_coord_sys0, &departure->next[pcgroup0]->next[pcgroup1]->vinf_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);


	// for(int i = 0; i < departure->num_next_groups; i++) {
	// 	attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[i]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true, 0, false);
	// 	attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[i]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false, MESH_VAL_ARRVINF, false);
	// 	plot_boundary(ir_coord_sys0, &departure->next[i]->dv_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
	// }
	print_timing_measurements(tm);
	free_timing_measurements(&tm);
	return;

	SegmentGroup *next_group = group->next[pcgroup1];

	start_time_measurement(&tm);

	if(1) {
		double quad_min_dep = next_group->prev->quad->corner[QUAD_NW]->pos.x;
		double quad_max_dep = next_group->prev->quad->corner[QUAD_NE]->pos.x;
		double quad_min_dur = next_group->prev->quad->corner[QUAD_SW]->pos.y;
		double quad_max_dur = next_group->prev->quad->corner[QUAD_NW]->pos.y;

		MeshPoint2 *p00 = create_mesh_point(vec2(quad_min_dep, quad_max_dur), NULL, 0);
		MeshPoint2 *p01 = create_mesh_point(vec2(quad_max_dep, quad_max_dur), NULL, 0);
		MeshPoint2 *p10 = create_mesh_point(vec2(quad_min_dep, quad_min_dur), NULL, 0);
		MeshPoint2 *p11 = create_mesh_point(vec2(quad_max_dep, quad_min_dur), NULL, 0);

		next_group->quad = create_quad_from_four_points(NULL, p00, p01, p10, p11, NULL);
		next_group->min_rf_level = group->min_rf_level;
		next_group->max_rf_level = group->max_rf_level;

		// split_to_refinement_level(next_group->quad, NULL, &new_boundary, next_group->min_rf_level, next_group->min_rf_level+3);
		split_to_refinement_level(next_group->quad, NULL, next_group->min_rf_level);
		printf("Num of Leaves: %d\n", get_quad_leaves(next_group->quad, NULL));
	}

	end_time_measurement(&tm, "Quad Generation and Splitting");
	start_time_measurement(&tm);

	if(1) {
		BoundaryFuncParams bound_func_params2 = {.soft_bdr = new_boundary, .hard_bdr = new_boundary};
		match_to_boundary(next_group->quad, &bound_func_params2, NULL, group->min_rf_level,  group->min_rf_level+4, false);
		printf("Num of Leaves: %d\n", get_quad_leaves(next_group->quad, NULL));
	}

	end_time_measurement(&tm, "Boundary matching next step");

	start_time_measurement(&tm);

	QuadPointPopFunc point_pop_func = {flyby_dur_pop_func, next_group};
	populate_quad_mesh_points(next_group->quad, &point_pop_func);

	if(1) {
		QuadList *quad_list = create_quad_list();
		get_quads_with_nan(next_group->quad, quad_list, MESH_VAL_ARRDATE);
		for(int i = 0; i < quad_list->num; i++) {
			free_quad(quad_list->quad[i], true);
		}
		free_quad_list(quad_list);
	}

	end_time_measurement(&tm, "Populate Quads with duration");
	start_time_measurement(&tm);


	if(1) {
		ErrorFuncParams err_func_params = {
			.max_error = 0.1,
			.val_idx = MESH_VAL_DUR
		};
		BoundaryFuncParams bound_func_params = {.soft_bdr = new_boundary};
		QuadBoundsFunc bounds_func = {quad_test_is_in_bounds_function, &bound_func_params};
		QuadErrorFunc error_func = {quad_test_abs_error_function, &err_func_params};
		QuadPointFunc point_func = {flyby_dur_func, next_group};

		int num_split_cycles = 0;

		QuadList *quad_list = create_quad_list();
		QuadList *quad_split_list = create_quad_list();

		get_quad_leaves(next_group->quad, quad_list);

		for(int i = 0; i < 100; i++) {
			num_split_cycles++;
			for(int j = 0; j < quad_list->num; j++) {
				update_quad_error_flag(quad_list->quad[j], &error_func);
				if(is_quad_flag(quad_list->quad[j], QUAD_FLAG_ACC_ERR) && quad_list->quad[j]->rf_level < group->max_rf_level) {
					append_to_quad_list(quad_split_list, quad_list->quad[j]);
					set_quad_flag(quad_list->quad[j], QUAD_FLAG_SPLIT);
				}
			}

			int num_splits = 0;
			clear_quad_list(quad_list);
			for(int j = 0; j < quad_split_list->num; j++) {
				num_splits += split_quad(quad_split_list->quad[j], &point_func, quad_list);
			}
			clear_quad_list(quad_split_list);

			printf("Number of Splits during cycle %d: %d\n", num_split_cycles, num_splits);

			for(int j = 0; j < quad_list->num; j++) {
				Quad *quad = quad_list->quad[j];
				if(!bounds_func.func(quad, bounds_func.params)) {
					remove_from_quad_list_at_idx(quad_list, j);
					free_quad(quad, true);
					j--;
				}
			}
			if(num_splits == 0) break;
		}

		free_quad_list(quad_list);
		free_quad_list(quad_split_list);
		printf("Num Split Cycles: %d\n", num_split_cycles);
		printf("Num of Leaves: %d\n", get_quad_leaves(next_group->quad, NULL));
	}

	end_time_measurement(&tm, "Divide & Conquer");

	start_time_measurement(&tm);
	QuadPointPopFunc point_pop_func2 = {flyby_rpe_pop_func, next_group};
	populate_quad_mesh_points(next_group->quad, &point_pop_func2);
	end_time_measurement(&tm, "Populate Quads with RPE");

	start_time_measurement(&tm);

	double rel_acc = 100;
	double min_rel_acc = 1e-2;
	ErrorFuncParams err_func_params = {
		.max_error = rel_acc/2,
		.val_idx = MESH_VAL_RPE
	};
	BoundaryFuncParams bound_func_params = {.soft_bdr = new_boundary};
	QuadBoundsFunc bounds_func = {quad_test_is_in_bounds_function, &bound_func_params};
	QuadErrorFunc error_func = {quad_test_rel_error_function, &err_func_params};
	QuadPointFunc point_func = {test_next, next_group};
	int num_split_cycles = 0;

	QuadList *quad_list = create_quad_list();
	QuadList *quad_split_list = create_quad_list();

	get_quad_leaves(next_group->quad, quad_list);

	for(int i = 0; i < 100; i++) {
		num_split_cycles++;
		for(int j = 0; j < quad_list->num; j++) {
			update_quad_error_flag(quad_list->quad[j], &error_func);
			if(is_quad_flag(quad_list->quad[j], QUAD_FLAG_SPLIT))
				append_to_quad_list(quad_split_list, quad_list->quad[j]);
		}

		int num_splits = 0;
		clear_quad_list(quad_list);
		for(int j = 0; j < quad_split_list->num; j++) {
			num_splits += split_quad(quad_split_list->quad[j], &point_func, quad_list);
		}
		clear_quad_list(quad_split_list);

		printf("Number of Splits during cycle %d: %d\n", num_split_cycles, num_splits);

		for(int j = 0; j < quad_list->num; j++) {
			Quad *quad = quad_list->quad[j];
			if(!bounds_func.func(quad, bounds_func.params)) {
				remove_from_quad_list_at_idx(quad_list, j);
				free_quad(quad, true);
				j--;
			}
		}
		if(num_splits == 0) {
			get_quad_leaves(next_group->quad, quad_list);
			for(int j = 0; j < quad_list->num; j++) {
				Quad *quad = quad_list->quad[j];
				bool no_valid_sol = true;
				for(int k = 0; k < 4; k++) {
					if(quad->corner[k]->val[MESH_VAL_RPE]*(rel_acc+1) / next_group->dep_body->radius > 1) {
						no_valid_sol = false; break;
					}
				}
				if(no_valid_sol && quad->center->val[MESH_VAL_RPE]*(rel_acc+1) / next_group->dep_body->radius > 1) {
					no_valid_sol = false;
				}
				if(no_valid_sol) {
					remove_from_quad_list_at_idx(quad_list, j);
					free_quad(quad, true);
					j--;
				}
			}

			rel_acc /= 2;
			if(rel_acc == min_rel_acc) break;
			if(rel_acc < min_rel_acc) rel_acc = min_rel_acc;
			err_func_params.max_error = rel_acc/2;
		}
	}

	free_quad_list(quad_list);
	free_quad_list(quad_split_list);
	printf("Num Split Cycles: %d\n", num_split_cycles);
	printf("Num of Leaves: %d\n", get_quad_leaves(next_group->quad, NULL));

	end_time_measurement(&tm, "RPE D&C");

	start_time_measurement(&tm);
	next_group->rpe_bdr = get_rpe_boundary(next_group);
	end_time_measurement(&tm, "RPE Boundary");


	start_time_measurement(&tm);
	group->vinf_bdr = combine_boundaries(next_group->rpe_bdr, new_boundary);
	end_time_measurement(&tm, "Combining RPE Boundary");


	attach_quad_to_coordinate_system(ir_coord_sys0, next_group->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, TRUE, MESH_VAL_DUR, TRUE);
	attach_quad_to_coordinate_system(ir_coord_sys1, next_group->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, TRUE, MESH_VAL_RPE, TRUE);
	// plot_boundary(ir_coord_sys0, new_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	// plot_boundary(ir_coord_sys0, &new_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
	// scatter_data2(ir_coord_sys0, rpe_bdr.lower_bdrs[0], CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	// scatter_data2(ir_coord_sys1, rpe_bdr.lower_bdrs[0], CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	// plot_scatter_boundary(ir_coord_sys1, &next_group->rpe_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
	plot_scatter_boundary(ir_coord_sys1, &group->vinf_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
	plot_boundary(ir_coord_sys0, &next_group->rpe_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, false, false);
	plot_boundary(ir_coord_sys0, &group->rpe_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, false, false);
	print_timing_measurements(tm);
	free_timing_measurements(&tm);
}




void draw_mesh_interpolated_points_error(cairo_t *cr, double width, double height, Mesh2 *mesh, double tolerance) {
	double step_dep = 0.5;
	double step_dur = 0.5;
	DataArray3 *absolute_error = data_array3_create();
	DataArray3 *relative_error = data_array3_create();
	DataArray2 *error_pos = data_array2_create();
	data_array2_append_new(error_pos, vec2(1e9, 1e9));
	data_array2_append_new(error_pos, vec2(-1e9, -1e9));

	int num_points = 0, num_errors = 0;

	for(int i = 0; i < mesh->num_triangles; i++) {
		Vector2 min, max;
		MeshTriangle2 tri2d = *mesh->triangles[i];
		find_2dtriangle_minmax(&tri2d, &min, &max);

		for(double jd_dep = min.x; jd_dep <= max.x; jd_dep += step_dep) {
			for(double dur = min.y; dur <= max.y; dur += step_dur) {
				Vector2 p = vec2(jd_dep, dur);
				if(is_inside_triangle(&tri2d, p)) {
					Vector3 tri3[3];
					struct ItinStep *ptr = NULL;
					for(int idx = 0; idx < 3; idx++) {
						ptr = mesh->triangles[i]->points[idx]->old_data;
						double vinf = mag_vec3(subtract_vec3(ptr->v_dep, ptr->prev->v_body));
						double dv_dep = dv_circ(ptr->prev->body, ir_dep_periapsis+ptr->prev->body->radius, vinf);

						tri3[idx].x = mesh->triangles[i]->points[idx]->pos.x;
						tri3[idx].y = mesh->triangles[i]->points[idx]->pos.y;
						tri3[idx].z = dv_dep;
					}
					double interpl_value = get_triangle_interpolated_value(tri3[0], tri3[1], tri3[2], p);

					Body *dep_body = ptr->prev->body;
					Body *arr_body = ptr->body;
					CelestSystem *system = ptr->body->orbit.cb->system;

					OSV osv0 = system->prop_method == ORB_ELEMENTS ?
						           osv_from_elements(dep_body->orbit, jd_dep) :
						           osv_from_ephem(dep_body->ephem, dep_body->num_ephems, jd_dep, system->cb);

					double jd_arr = jd_dep + dur;

					OSV osv1 = system->prop_method == ORB_ELEMENTS ?
								osv_from_elements(arr_body->orbit, jd_arr) :
								osv_from_ephem(arr_body->ephem, arr_body->num_ephems, jd_arr, system->cb);

					Lambert3 tf = calc_lambert3(osv0.r, osv1.r, (jd_arr - jd_dep) * 86400, system->cb);
					double vinf = mag_vec3(subtract_vec3(tf.v0, osv0.v));
					double dv_dep = dv_circ(ptr->prev->body, ir_dep_periapsis+ptr->prev->body->radius, vinf);

					num_points++;
					Vector2 *error_data = data_array2_get_data(error_pos);
					if(jd_dep-2.43418e+06 < error_data[0].x) error_data[0].x = jd_dep-2.43418e+06;
					if(dur < error_data[0].y) error_data[0].y = dur;
					if(jd_dep-2.43418e+06 > error_data[1].x) error_data[1].x = jd_dep-2.43418e+06;
					if(dur > error_data[1].y) error_data[1].y = dur;
					if(fabs(dv_dep-interpl_value) > tolerance) {
						num_errors++;
						data_array2_append_new(error_pos, vec2(jd_dep-2.43418e+06, dur));
						// data_array3_append_new(absolute_error, jd_dep-2.43418e+06, dur, fabs(dv_dep-interpl_value));
						data_array3_append_new(absolute_error, vec3(jd_dep, dur, fabs(dv_dep-interpl_value)));
						data_array3_append_new(relative_error, vec3(jd_dep-2.43418e+06, dur, fabs(dv_dep-interpl_value)/dv_dep));
					}
				}
			}
		}
	}
	// print_data_array3(relative_error, "dep", "dur", "rel_error");
	// print_data_array3(error, "dep", "dur", "error");
	printf(" %d / %d   (%.4f %%)\n", num_errors, num_points, (num_errors/(double)num_points)*100);

	scatter_data3(ir_coord_sys1, absolute_error, CS_AXIS_DATE, CS_AXIS_DURATION, CS_AXIS_NUMBER, true);
	draw_scatter_from_data_array(cr, width, height, error_pos);
}


G_MODULE_EXPORT void on_calc_ir2() {
	char *string;

	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindepdate));
	double min_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdepdate));
	double max_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindur));
	double min_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdur));
	double max_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_tolerance));
	double tolerance = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_numdeps));
	double target_numdeps = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdv));
	double max_depdv = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup0));
	int pcgroup0 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup1));
	int pcgroup1 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup2));
	int pcgroup2 = (int) strtod(string, NULL);

	// good transfers Earth-Venus-Mars:
	// Departure (Earth): | 1959-08-23 00:00:00
	// Fly-By 1 (Venus): | 1960-02-05 16:44:38 |  Periapsis: 3944.75km (dur = 166 days)
	// Fly-By 2 (Mars): | 1960-05-21 08:08:34 |  Periapsis: 143.39km (dur = 106 days)
	// Arrival (Earth): | 1960-11-26 18:38:42 (dur = 189 days)

	Body *body_seq[] = {
		get_body_by_name("Earth", ir_system),
		get_body_by_name("Venus", ir_system),
		get_body_by_name("Mars", ir_system),
		get_body_by_name("Earth", ir_system)
	};

	double dep_periapsis = body_seq[0]->atmo_alt + ir_dep_periapsis;

	int num_bodies = sizeof(body_seq)/sizeof(Body*);
	SegmentGroup *departure = calc_interpolation_based_itins(body_seq, num_bodies, ir_system, min_dep, max_dep, min_dur, max_dur, dep_periapsis, max_depdv, dep_periapsis, max_depdv);

	printf("%d\n", departure->num_next_groups);
	clear_coordinate_system(ir_coord_sys0);
	clear_coordinate_system(ir_coord_sys1);
	// attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[pcgroup0]->next[pcgroup1]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true, 0, false);
	// attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[pcgroup0]->next[pcgroup1]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_DATE, false, MESH_VAL_ARRDATE, false);
	// attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[pcgroup0]->next[pcgroup1]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_DATE, false, 0, false);
	//
	// attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[pcgroup0]->next[pcgroup1]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false, MESH_VAL_DUR, false);
	//
	// plot_boundary(ir_coord_sys0, &departure->next[pcgroup0]->next[pcgroup1]->conj_opp_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);


	for(int i = 0; i < departure->num_next_groups; i++) {
		// plot_boundary(ir_coord_sys0, &departure->next[i]->dv_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
		// attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[i]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true, 0, false);
		// attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[i]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false, MESH_VAL_ARRVINF, false);
		// attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[i]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false, MESH_VAL_ARRDATE, false);
		// attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[i]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_DATE, false, MESH_VAL_ARRDATE, false);
		// plot_boundary(ir_coord_sys0, &departure->next[i]->dv_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
		// plot_boundary(ir_coord_sys1, &departure->next[i]->group_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);

		for(int j = 0; j < departure->next[i]->num_next_groups; j++) {
			// attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[i]->next[j]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true, 0, false);
			// attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[i]->next[j]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false, MESH_VAL_ARRVINF, false);
			// attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[i]->next[j]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false, MESH_VAL_RPE, false);
			// attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[i]->next[j]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false, MESH_VAL_DUR, false);
			//
			// plot_boundary(ir_coord_sys0, &departure->next[i]->next[j]->vinf_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
			// plot_scatter_boundary(ir_coord_sys1, &departure->next[i]->next[j]->vinf_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
			//
			// plot_boundary(ir_coord_sys0, &departure->next[i]->next[j]->conj_opp_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
			// plot_boundary(ir_coord_sys0, &departure->next[i]->next[j]->group_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
			// plot_boundary(ir_coord_sys0, &departure->next[i]->next[j]->dv_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
			// plot_scatter_boundary(ir_coord_sys0, &departure->next[i]->next[j]->group_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
			// plot_data2(ir_coord_sys0, departure->next[i]->next[j]->vinf_struct_array.vinf_line, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
			for(int k = 0; k < departure->next[i]->next[j]->num_next_groups; k++) {
				SegmentGroup *group = departure->next[i]->next[j]->next[k];
				int num_leaves = get_quad_leaves(group->quad, NULL);
				printf("NUM LEAVES: %d\n", num_leaves);
				if(num_leaves == 0) continue;

				// attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[i]->next[j]->next[k]->quad, CS_PLOT_TYPE_QUAD_SKELETON, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true, -1, false);
				// attach_quad_to_coordinate_system(ir_coord_sys0, departure->next[i]->next[j]->next[k]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false, MESH_VAL_ARRVINF, false);
				// attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[i]->next[j]->next[k]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false, MESH_VAL_RPE, false);
				attach_quad_to_coordinate_system(ir_coord_sys1, departure->next[i]->next[j]->next[k]->quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_DATE, false, MESH_VAL_ARRDATE, false);
				//
				// plot_data2(ir_coord_sys0, departure->next[i]->next[j]->next[k]->vinf_struct_array.vinf_line, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
				// plot_data2(ir_coord_sys0, departure->next[i]->next[j]->next[k]->vinf_struct_array.dur_line, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
				// plot_boundary(ir_coord_sys0, &departure->next[i]->next[j]->conj_opp_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
				// plot_boundary(ir_coord_sys0, &departure->next[i]->next[j]->group_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
				plot_boundary(ir_coord_sys1, &departure->next[i]->next[j]->next[k]->group_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
				// plot_scatter_boundary(ir_coord_sys0, &departure->next[i]->next[j]->group_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true, false);
				// plot_data2(ir_coord_sys0, departure->next[i]->next[j]->vinf_struct_array.vinf_line, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
			}
		}
	}
}


G_MODULE_EXPORT void on_calc_ir2__() {
	TimingMeasurements tm = init_timing_measurements();
	char *string;

	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindepdate));
	double min_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdepdate));
	double max_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindur));
	double min_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdur));
	double max_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_tolerance));
	double tolerance = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_numdeps));
	double target_numdeps = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdv));
	double max_depdv = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup0));
	int pcgroup0 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup1));
	int pcgroup1 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup2));
	int pcgroup2 = (int) strtod(string, NULL);

	start_time_measurement(&tm);

	DataArray2 *array = data_array2_create();

	// good transfers Earth-Venus-Mars:
	// Departure (Earth): | 1959-08-23 00:00:00
	// Fly-By 1 (Venus): | 1960-02-05 16:44:38 |  Periapsis: 3944.75km (dur = 166 days)
	// Fly-By 2 (Mars): | 1960-05-21 08:08:34 |  Periapsis: 143.39km (dur = 106 days)
	// Arrival (Earth): | 1960-11-26 18:38:42

	// Body *dep_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_depbody))];
	// Body *arr_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_arrbody))];
	// Body *body_tf = get_body_by_name("Mars", ir_system);



	double jd_dep = min_dep+tolerance;
	Datetime min_date = {1960, 01, 1};
	Datetime max_date = {1961, 1, 1};
	min_dur = 90;
	max_dur = 700;
	min_dep = convert_date_JD(min_date);
	max_dep = convert_date_JD(max_date);

	Body *dep_body = get_body_by_name("Venus", ir_system);
	Body *arr_body = get_body_by_name("Mars", ir_system);

	SegmentGroup *departure = new_segment_group(dep_body, NULL, ir_system, LAMBERT_BRANCH_LEFT);

	int shift = get_opp_conj_min_shift(dep_body, arr_body, ir_system, min_dep, max_dep, min_dur, max_dur);
	bool group_was_valid = true;

	while(group_was_valid) {
		SegmentGroup *new_group = new_segment_group(dep_body, arr_body, ir_system, LAMBERT_BRANCH_LEFT);
		set_opposition_conjunction_group_boundary2(new_group, shift, min_dep, max_dep, min_dur, max_dur);

		if(data_array2_get_max(new_group->conj_opp_bdr.upper_bdrs[0]).y >= min_dur &&
			data_array2_get_min(new_group->conj_opp_bdr.lower_bdrs[0]).y <= max_dur) {
			append_to_segment_group(departure, new_group);
		} else {
			free_segment_group(new_group);
			group_was_valid = false;
			break;
		}
		shift++;
	}
	printf("Number of Departure Groups: %d\n\n", departure->num_next_groups);

	end_time_measurement(&tm, "Finding first Groups");
	// print_timing_measurements(tm);
	// free_timing_measurements(&tm);
	//
	// printf("%lu\n", data_array2_size(departure->next[pcgroup0]->group_bdr.lower_bdrs[0]));
	//
	// plot_scatter_boundary(ir_coord_sys0, departure->next[pcgroup0]->group_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true);
	// return;

	//
	// start_time_measurement(&tm);
	// group->vinf_array = calc_min_vinf_line(group, min_dep, max_dep, min_dur, max_dur, ir_dep_periapsis, max_depdv, 1);
	// end_time_measurement(&tm, "Vinf line");
	// // plot_scatter_boundary(ir_coord_sys0, group->group_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	// plot_scatter_data2(ir_coord_sys0, group->vinf_array, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	// scatter_data2(ir_coord_sys1, group->vinf_array, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	//
	// start_time_measurement(&tm);
	// DataArray3 *all_vinf = calc_min_vinf_line2(group, min_dep, max_dep, min_dur, max_dur, ir_dep_periapsis, max_depdv, 1);
	// end_time_measurement(&tm, "Vinf line2");
	// scatter_data3(ir_coord_sys1, all_vinf, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	//
	// print_timing_measurements(tm);
	// free_timing_measurements(&tm);
	// return;


	// start_time_measurement(&tm);
	// for(int i = 0; i < departure->num_next_groups; i++) {
	// 	SegmentGroup *group = departure->next[i];
	// 	group->vinf_array = calc_min_vinf_line(group, min_dep, max_dep, min_dur, max_dur, ir_dep_periapsis, max_depdv, 1);
	// 	// plot_scatter_boundary(ir_coord_sys0, group->group_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	// 	// plot_scatter_data2(ir_coord_sys0, group->vinf_array, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	// }
	// end_time_measurement(&tm, "Vinf line");
	// start_time_measurement(&tm);
	// for(int i = 0; i < departure->num_next_groups; i++) {
	// 	SegmentGroup *group = departure->next[i];
	// 	VinfStructArray vinf_struct_array = calc_min_vinf_line2(group, min_dep, max_dep, min_dur, max_dur, ir_dep_periapsis, max_depdv, 1);
	// 	// scatter_data2(ir_coord_sys1, vinf_struct_array.vinf_line, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
	// }
	// end_time_measurement(&tm, "Vinf line2");
	//
	// print_timing_measurements(tm);
	// free_timing_measurements(&tm);
	// return;
	SegmentGroup *group = departure->next[pcgroup0];

	// plot_scatter_data2(ir_coord_sys0, group->vinf_array, CS_AXIS_DATE, CS_AXIS_NUMBER, false);

	start_time_measurement(&tm);
	group->vinf_struct_array = calc_min_vinf_line2(group, min_dep, max_dep, min_dur, max_dur, 1);
	end_time_measurement(&tm, "Vinf Lines");

	printf("%lu %lu\n", data_array2_size(group->vinf_struct_array.dur_line), group->vinf_struct_array.num);

	for(int i = 0; i < data_array2_size(group->vinf_struct_array.dur_line); i++) {
		printf("%f\n", data_array2_get(group->vinf_struct_array.dur_line, i).x - group->vinf_struct_array.vinf_arr[i].jd_dep);
	}



	// min_dur = interpolate_from_sorted_data_array2(group->group_bdr.lower_bdrs[0], jd_dep);
	// max_dur = interpolate_from_sorted_data_array2(group->group_bdr.upper_bdrs[0], jd_dep);
	// if(min_dur < 90) min_dur = 90;
	//
	// printf("%f  %f\n", min_dur, max_dur);
	//
	// double neg_tol_dur = min_dur-1;
	// double pos_tol_dur = min_dur+1;
	// min_dur = find_local_opp_conj(group->dep_body, group->arr_body, group->system, jd_dep, neg_tol_dur, pos_tol_dur);
	// neg_tol_dur = max_dur-1;
	// pos_tol_dur = max_dur+1;
	// max_dur = find_local_opp_conj(group->dep_body, group->arr_body, group->system, jd_dep, neg_tol_dur, pos_tol_dur);
	// printf("%f  %f\n", min_dur, max_dur);
	//
	//
	//
	// if(min_dur < 90) min_dur = 90;
	// if(max_dur > 700) max_dur = 700;
	//
	// double dt0 = (min_dur)*86400;
	// double dt1 = (max_dur)*86400;
	// DataArray2 *vinf_array = find_local_min_vinf_array(jd_dep, group->dep_body, group->arr_body, group->system, dt0, dt1, 1);
	// printf("%f\n", data_array2_get_min(vinf_array).y);
	// plot_scatter_data2(ir_coord_sys1, vinf_array, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	// // return;
	// //
	// //
	// //
	// // DataArray2 *array_max1 = find_local_max_vinf_array(jd_dep, dep_body, arr_body, ir_system, dt0, dt1, 1);
	// // dt0 = (max_dur-50)*86400;
	// // dt1 = (max_dur+50)*86400;
	// // DataArray2 *array_max2 = find_local_max_vinf_array(jd_dep, dep_body, arr_body, ir_system, dt0, dt1, 1);
	// //
	// // plot_scatter_data2(ir_coord_sys1, array_max1, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true);
	// // plot_scatter_data2(ir_coord_sys1, array_max2, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);

	print_timing_measurements(tm);
	free_timing_measurements(&tm);
}



G_MODULE_EXPORT void on_calc_ir2_() {
	TimingMeasurements tm = init_timing_measurements();
	char *string;

	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindepdate));
	double min_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdepdate));
	double max_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindur));
	double min_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdur));
	double max_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_tolerance));
	double tolerance = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_numdeps));
	double target_numdeps = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdv));
	double max_depdv = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup0));
	int pcgroup0 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup1));
	int pcgroup1 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup2));
	int pcgroup2 = (int) strtod(string, NULL);

	start_time_measurement(&tm);

	DataArray2 *array = data_array2_create();

	// good transfers Earth-Venus-Mars:
	// Departure (Earth): | 1959-08-23 00:00:00
	// Fly-By 1 (Venus): | 1960-02-05 16:44:38 |  Periapsis: 3944.75km (dur = 166 days)
	// Fly-By 2 (Mars): | 1960-05-21 08:08:34 |  Periapsis: 143.39km (dur = 106 days)
	// Arrival (Earth): | 1960-11-26 18:38:42

	// Body *dep_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_depbody))];
	// Body *arr_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_arrbody))];
	// Body *body_tf = get_body_by_name("Mars", ir_system);




	double jd_dep = min_dep + tolerance;
	Datetime min_date = {1960, 01, 1};
	Datetime max_date = {1960, 06, 1};
	min_dur = 90;
	max_dur = 700;
	min_dep = convert_date_JD(min_date);
	max_dep = convert_date_JD(max_date);

	Body *dep_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_arrbody))];
	Body *arr_body = get_body_by_name("Mars", ir_system);

	SegmentGroup *departure = new_segment_group(dep_body, NULL, ir_system, LAMBERT_BRANCH_LEFT);

	int shift = get_opp_conj_min_shift(dep_body, arr_body, ir_system, min_dep, max_dep, min_dur, max_dur);
	bool group_was_valid = true;

	while(group_was_valid) {
		SegmentGroup *new_group = new_segment_group(dep_body, arr_body, ir_system, LAMBERT_BRANCH_LEFT);
		set_opposition_conjunction_group_boundary(new_group, shift, min_dep, max_dep, min_dur, max_dur, false);

		if(data_array2_get_max(new_group->conj_opp_bdr.upper_bdrs[0]).y >= min_dur &&
			data_array2_get_min(new_group->conj_opp_bdr.lower_bdrs[0]).y <= max_dur) {
			append_to_segment_group(departure, new_group);
			} else {
				free_segment_group(new_group);
				group_was_valid = false;
				break;
			}
		shift++;
	}
	printf("Number of Departure Groups: %d\n\n", departure->num_next_groups);

	end_time_measurement(&tm, "Finding first Groups");

	// plot_boundary(ir_coord_sys0, departure->next[pcgroup0]->group_bdr, CS_AXIS_DATE, CS_AXIS_NUMBER, true);

	// Datetime date = {1960, 03, 8};
	// double jd_dep = convert_date_JD(date);
	// min_dur = 90;
	// max_dur = 307;
	min_dur = interpolate_from_sorted_data_array2(departure->next[pcgroup0]->conj_opp_bdr.lower_bdrs[0], jd_dep);
	max_dur = interpolate_from_sorted_data_array2(departure->next[pcgroup0]->conj_opp_bdr.upper_bdrs[0], jd_dep);
	if(min_dur < 90) min_dur = 90;
	printf("%f  %f\n", min_dur, max_dur);
	double dur = min_dur;
	double dur_step = 0.1;

	OSV osv_dep = ir_system->prop_method == ORB_ELEMENTS ?
				osv_from_elements(dep_body->orbit, jd_dep) :
				osv_from_ephem(dep_body->ephem, dep_body->num_ephems, jd_dep, ir_system->cb);

	while(dur < max_dur) {
		double jd_arr = jd_dep + dur;
		OSV osv_arr = ir_system->prop_method == ORB_ELEMENTS ?
				osv_from_elements(arr_body->orbit, jd_arr) :
				osv_from_ephem(arr_body->ephem, arr_body->num_ephems, jd_arr, ir_system->cb);

		Lambert3 new_transfer = calc_lambert3(osv_dep.r, osv_arr.r, dur*86400, ir_system->cb);
		double vinf = fabs(mag_vec3(subtract_vec3(new_transfer.v0, osv_dep.v)));

		data_array2_append_new(array, vec2(dur, vinf));

		dur += dur_step;
	}

	min_dur = 90;
	max_dur = 700;

	departure->next[pcgroup0]->vinf_array = calc_min_vinf_line(departure->next[pcgroup0], min_dep, max_dep, min_dur, max_dur, ir_dep_periapsis, max_depdv, 1);

	DataArray2 *grad = data_array2_get_gradient(array);
	DataArray2 *grad2 = data_array2_get_gradient(grad);
	plot_scatter_data2(ir_coord_sys1, array, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	plot_scatter_data2(ir_coord_sys0, departure->next[pcgroup0]->vinf_array, CS_AXIS_DATE, CS_AXIS_NUMBER, true);
	// plot_data2(ir_coord_sys1, grad, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true);
	// plot_data2(ir_coord_sys1, grad2, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true);


	print_timing_measurements(tm);
	free_timing_measurements(&tm);
}

double bdr_test_function(double x, double y) {
	return sqrt(x*x + y*y) + 0.5*y+0.3*x-10*sin(0.1*x)+5*sin(0.2*y);
}

void bdr_test_pop_func(MeshPoint2 *mesh_point, void *ptr) {
	double x = mesh_point->pos.x;
	double y = mesh_point->pos.y;

	double *array = malloc(sizeof(double));
	array[0] = bdr_test_function(x, y);

	mesh_point->val = array;
	mesh_point->num_val = 1;
}

MeshPoint2 * bdr_test_func(double x, double y, void *params_p) {
	double *array = malloc(sizeof(double));
	array[0] = bdr_test_function(x, y);

	MeshPoint2 *new_mesh_point = create_mesh_point(vec2(x, y), array, 1);

	return new_mesh_point;
}


G_MODULE_EXPORT void on_calc_ir3() {
	DataArray2 *arr_u = data_array2_create();
	DataArray2 *arr_l = data_array2_create();

	data_array2_append_new(arr_u, vec2(0, 100));
	data_array2_append_new(arr_u, vec2(10, 100));
	data_array2_append_new(arr_u, vec2(20, 100));
	data_array2_append_new(arr_u, vec2(30, 100));
	data_array2_append_new(arr_u, vec2(40, 100));
	data_array2_append_new(arr_u, vec2(50, 100));
	data_array2_append_new(arr_u, vec2(60, 100));
	data_array2_append_new(arr_u, vec2(70, 100));
	data_array2_append_new(arr_u, vec2(80, 100));
	data_array2_append_new(arr_u, vec2(90, 100));
	data_array2_append_new(arr_u, vec2(100, 100));


	data_array2_append_new(arr_l, vec2(0, 10));
	data_array2_append_new(arr_l, vec2(10, 10));
	data_array2_append_new(arr_l, vec2(20, 10));
	data_array2_append_new(arr_l, vec2(30, 10));
	data_array2_append_new(arr_l, vec2(40, 10));
	data_array2_append_new(arr_l, vec2(50, 10));
	data_array2_append_new(arr_l, vec2(60, 10));
	data_array2_append_new(arr_l, vec2(70, 10));
	data_array2_append_new(arr_l, vec2(80, 10));
	data_array2_append_new(arr_l, vec2(90, 10));
	data_array2_append_new(arr_l, vec2(100, 10));

	Boundary *bdr0 = malloc(sizeof(Boundary));
	*bdr0 = create_new_boundary();
	append_to_boundary(bdr0, arr_u, arr_l);


	arr_u = data_array2_create();
	arr_l = data_array2_create();

	data_array2_append_new(arr_u, vec2(10, 90));
	data_array2_append_new(arr_u, vec2(12, 95));
	data_array2_append_new(arr_u, vec2(25, 120));
	data_array2_append_new(arr_u, vec2(62, 80));
	data_array2_append_new(arr_u, vec2(81, 50));


	data_array2_append_new(arr_l, vec2(10, 90));
	data_array2_append_new(arr_l, vec2(12, 30));
	data_array2_append_new(arr_l, vec2(25, 11));
	data_array2_append_new(arr_l, vec2(62, -1));
	data_array2_append_new(arr_l, vec2(81, 50));

	Boundary *bdr1 = malloc(sizeof(Boundary));
	*bdr1 = create_new_boundary();
	append_to_boundary(bdr1, arr_u, arr_l);


	Boundary *bdr2 = malloc(sizeof(Boundary));
	*bdr2 = combine_boundaries(*bdr0, *bdr1);

	plot_scatter_boundary(ir_coord_sys0, bdr0, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true, true);
	plot_scatter_boundary(ir_coord_sys0, bdr1, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true, false);
	plot_scatter_boundary(ir_coord_sys1, bdr2, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true, false);

	return;
	TimingMeasurements tm = init_timing_measurements();
	char *string;

	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindepdate));
	double min_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdepdate));
	double max_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindur));
	double min_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdur));
	double max_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_tolerance));
	double tolerance = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_numdeps));
	double target_numdeps = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdv));
	double max_depdv = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup0));
	int pcgroup0 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup1));
	int pcgroup1 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup2));
	int pcgroup2 = (int) strtod(string, NULL);

	start_time_measurement(&tm);

	DataArray2 *array = data_array2_create();

	// good transfers Earth-Venus-Mars:
	// Departure (Earth): | 1959-08-23 00:00:00
	// Fly-By 1 (Venus): | 1960-02-05 16:44:38 |  Periapsis: 3944.75km (dur = 166 days)
	// Fly-By 2 (Mars): | 1960-05-21 08:08:34 |  Periapsis: 143.39km (dur = 106 days)
	// Arrival (Earth): | 1960-11-26 18:38:42

	// Body *dep_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_depbody))];
	// Body *arr_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_arrbody))];
	// Body *body_tf = get_body_by_name("Mars", ir_system);



	double jd_dep = min_dep;
	Datetime min_date = {1960, 01, 1};
	Datetime max_date = {1960, 9, 1};
	min_dur = 90;
	max_dur = 700;
	min_dep = convert_date_JD(min_date);
	max_dep = convert_date_JD(max_date);

	Body *dep_body = get_body_by_name("Venus", ir_system);
	Body *arr_body = get_body_by_name("Mars", ir_system);

	SegmentGroup *departure = new_segment_group(dep_body, NULL, ir_system, LAMBERT_BRANCH_LEFT);

	int shift = get_opp_conj_min_shift(dep_body, arr_body, ir_system, min_dep, max_dep, min_dur, max_dur);
	bool group_was_valid = true;

	while(group_was_valid) {
		SegmentGroup *new_group = new_segment_group(dep_body, arr_body, ir_system, LAMBERT_BRANCH_LEFT);
		// set_opposition_conjunction_group_boundary(new_group, shift, min_dep, max_dep, min_dur, max_dur, false);
		set_opposition_conjunction_group_boundary2(new_group, shift, min_dep, max_dep, min_dur, max_dur);

		if(data_array2_get_max(new_group->conj_opp_bdr.upper_bdrs[0]).y >= min_dur &&
			data_array2_get_min(new_group->conj_opp_bdr.lower_bdrs[0]).y <= max_dur) {
			append_to_segment_group(departure, new_group);
			} else {
				free_segment_group(new_group);
				group_was_valid = false;
				break;
			}
		shift++;
	}
	printf("Number of Departure Groups: %d\n\n", departure->num_next_groups);

	end_time_measurement(&tm, "Finding first Groups");

	SegmentGroup *group = departure->next[pcgroup0];

	min_dur = interpolate_from_sorted_data_array2(group->conj_opp_bdr.lower_bdrs[0], jd_dep);
	max_dur = interpolate_from_sorted_data_array2(group->conj_opp_bdr.upper_bdrs[0], jd_dep);
	if(min_dur < 90) min_dur = 90;

	printf("%f  %f\n", min_dur, max_dur);

	start_time_measurement(&tm);
	double dt0 = (min_dur-0.5)*86400;
	double dt1 = (min_dur+0.5)*86400;
	DataArray2 *array_max1 = find_local_max_vinf_array(jd_dep, dep_body, arr_body, ir_system, dt0, dt1, 1);
	end_time_measurement(&tm, "Max finding");
	start_time_measurement(&tm);
	dt0 = (max_dur-50)*86400;
	dt1 = (max_dur+50)*86400;
	double opp = find_local_opp_conj(dep_body, arr_body, ir_system, jd_dep, min_dur-5, min_dur+5);
	end_time_measurement(&tm, "Root finding");

	plot_scatter_data2(ir_coord_sys0, array_max1, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true);
	// plot_scatter_data2(ir_coord_sys1, opp, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true);
	printf("%f \n", opp);
	print_timing_measurements(tm);
	free_timing_measurements(&tm);
}

G_MODULE_EXPORT void on_calc_ir3__() {
	clear_coordinate_system(ir_coord_sys0);
	clear_coordinate_system(ir_coord_sys1);
	return;
	TimingMeasurements tm = init_timing_measurements();
	char *string;

	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindepdate));
	double min_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdepdate));
	double max_dep = convert_date_JD(date_from_string(string, DATE_ISO));
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindur));
	double min_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdur));
	double max_dur = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_tolerance));
	double tolerance = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_numdeps));
	double target_numdeps = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdv));
	double max_depdv = strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup0));
	int pcgroup0 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup1));
	int pcgroup1 = (int) strtod(string, NULL);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup2));
	int pcgroup2 = (int) strtod(string, NULL);

	start_time_measurement(&tm);

	Body *dep_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_depbody))];
	Body *arr_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_arrbody))];

	Datetime date = {1959, 06, 7};
	// Datetime date = {1959, 03, 8};
	double jd_dep = convert_date_JD(date)+0.5;
	// double cent_peak = 146.645;
	double cent_peak = 147.052;
	min_dur = cent_peak;
	max_dur = 250;
	// max_dur = cent_peak;
	// min_dur = 40;
	// min_dur = 70;
	// max_dur = 182.5;
	double target_y = max_depdv;

	OSV osv_dep = ir_system->prop_method == ORB_ELEMENTS ?
				osv_from_elements(dep_body->orbit, jd_dep) :
				osv_from_ephem(dep_body->ephem, dep_body->num_ephems, jd_dep, ir_system->cb);


	double diff = 1e20;
	double last_dur = 1e20;
	double dur = min_dur;
	DataArray2 *array1 = data_array2_create();

	start_time_measurement(&tm);

	for(int i = 0; i < pcgroup2; i++) {
		double jd_arr = jd_dep + dur;
		OSV osv_arr = ir_system->prop_method == ORB_ELEMENTS ?
				osv_from_elements(arr_body->orbit, jd_arr) :
				osv_from_ephem(arr_body->ephem, arr_body->num_ephems, jd_arr, ir_system->cb);

		Lambert3 new_transfer = calc_lambert3(osv_dep.r, osv_arr.r, dur*86400, ir_system->cb);
		double vinf = fabs(mag_vec3(subtract_vec3(new_transfer.v0, osv_dep.v)));
		diff = vinf - target_y;

		data_array2_insert_new(array1, vec2(dur, diff));

		last_dur = dur;
		if(!can_be_negative_monot_deriv(array1)) break;
		if(dur == min_dur) dur = max_dur;
		else if(dur == max_dur) dur = (min_dur+max_dur)/2;
		else dur = root_finder_monot_deriv_next_x(array1, true);

		if(fabs(diff) < 1e-2 || isnan(dur)) break;
	}

	end_time_measurement(&tm, "1");

	diff = 1e20;
	last_dur = 1e20;
	dur = min_dur;
	DataArray2 *array2 = data_array2_create();

	start_time_measurement(&tm);

	for(int i = 0; i < pcgroup2; i++) {
		double jd_arr = jd_dep + dur;
		OSV osv_arr = ir_system->prop_method == ORB_ELEMENTS ?
				osv_from_elements(arr_body->orbit, jd_arr) :
				osv_from_ephem(arr_body->ephem, arr_body->num_ephems, jd_arr, ir_system->cb);

		Lambert3 new_transfer = calc_lambert3(osv_dep.r, osv_arr.r, dur*86400, ir_system->cb);
		double vinf = fabs(mag_vec3(subtract_vec3(new_transfer.v0, osv_dep.v)));
		diff = vinf - target_y;

		data_array2_insert_new(array2, vec2(dur, diff));

		last_dur = dur;
		if(dur == min_dur) dur = max_dur;
		else if(dur == max_dur) dur = (min_dur+max_dur)/2;
		else dur = root_finder_single_minimum_func_next_x(array2, false, 0.25, 1e-9);

		if(fabs(diff) < 1e-2 || isnan(dur)) break;
	}
	end_time_measurement(&tm, "2");
	printf("%lu  %lu\n", data_array2_size(array1), data_array2_size(array2));


	DataArray2 *array1_n = data_array2_create();
	DataArray2 *array2_n = data_array2_create();
	DataArray1 *array1_n1 = data_array1_create();
	DataArray1 *array2_n1 = data_array1_create();
	DataArray2 *array1_ = data_array2_create();
	DataArray2 *array2_ = data_array2_create();
	start_time_measurement(&tm);
	for(double t_vinf = 100; t_vinf < 12000; t_vinf += 1) {
		diff = 1e20;
		last_dur = 1e20;
		dur = min_dur;
		int n1 = 0;
		data_array2_clear(array1_);
		data_array2_clear(array2_);

		for(int i = 0; i < pcgroup2; i++) {
			n1++;
			double jd_arr = jd_dep + dur;
			OSV osv_arr = ir_system->prop_method == ORB_ELEMENTS ?
					osv_from_elements(arr_body->orbit, jd_arr) :
					osv_from_ephem(arr_body->ephem, arr_body->num_ephems, jd_arr, ir_system->cb);

			Lambert3 new_transfer = calc_lambert3(osv_dep.r, osv_arr.r, dur*86400, ir_system->cb);
			double vinf = fabs(mag_vec3(subtract_vec3(new_transfer.v0, osv_dep.v)));
			diff = vinf - t_vinf;

			data_array2_insert_new(array1_, vec2(dur, diff));

			last_dur = dur;
			if(!can_be_negative_monot_deriv(array1_)) break;
			if(dur == min_dur) dur = max_dur;
			else if(dur == max_dur) dur = (min_dur+max_dur)/2;
			else dur = root_finder_monot_deriv_next_x(array1_, true);

			if(fabs(diff) < 1e-4 || isnan(dur)) break;
		}

		diff = 1e20;
		last_dur = 1e20;
		dur = min_dur;
		int n2 = 0;

		for(int i = 0; i < pcgroup2; i++) {
			n2++;
			double jd_arr = jd_dep + dur;
			OSV osv_arr = ir_system->prop_method == ORB_ELEMENTS ?
					osv_from_elements(arr_body->orbit, jd_arr) :
					osv_from_ephem(arr_body->ephem, arr_body->num_ephems, jd_arr, ir_system->cb);

			Lambert3 new_transfer = calc_lambert3(osv_dep.r, osv_arr.r, dur*86400, ir_system->cb);
			double vinf = fabs(mag_vec3(subtract_vec3(new_transfer.v0, osv_dep.v)));
			diff = vinf - t_vinf;

			data_array2_insert_new(array2_, vec2(dur, diff));

			last_dur = dur;
			// if(!can_be_negative_monot_deriv(array2_)) break;
			if(dur == min_dur) dur = max_dur;
			else if(dur == max_dur) dur = (min_dur+max_dur)/2;
			else dur = root_finder_single_minimum_func_next_x(array2_, false, 0.25, 1e-9);

			if(fabs(diff) < 1e-4 || isnan(dur)) break;
		}
		data_array2_append_new(array1_n, vec2(t_vinf, n1));
		data_array2_append_new(array2_n, vec2(t_vinf, n2));
		data_array1_insert_new(array1_n1, n1);
		data_array1_insert_new(array2_n1, n2);
	}
	end_time_measurement(&tm, "test");


	plot_scatter_data2(ir_coord_sys0, array1, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true);
	plot_scatter_data2(ir_coord_sys0, array2, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	// plot_scatter_data2(ir_coord_sys1, data_array2_get_gradient(array1), CS_AXIS_NUMBER, CS_AXIS_NUMBER, true);
	// plot_scatter_data2(ir_coord_sys1, data_array2_get_gradient(array2), CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	plot_scatter_data2(ir_coord_sys1, array1_n, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true);
	plot_scatter_data2(ir_coord_sys1, array2_n, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
	print_data_array1_boxplot(array1_n1);
	print_data_array1_boxplot(array2_n1);

	print_timing_measurements(tm);
	free_timing_measurements(&tm);
}








// G_MODULE_EXPORT void on_calc_ir2() {
// 	TimingMeasurements tm = init_timing_measurements();
// 	char *string;
//
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindepdate));
// 	double min_dep = convert_date_JD(date_from_string(string, DATE_ISO));
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdepdate));
// 	double max_dep = convert_date_JD(date_from_string(string, DATE_ISO));
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindur));
// 	double min_dur = strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdur));
// 	double max_dur = strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_tolerance));
// 	double tolerance = strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_numdeps));
// 	double target_numdeps = strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdv));
// 	double max_depdv = strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup0));
// 	int pcgroup0 = (int) strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup1));
// 	int pcgroup1 = (int) strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup2));
// 	int pcgroup2 = (int) strtod(string, NULL);
//
// 	Body *dep_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_depbody))];
// 	Body *arr_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_arrbody))];
//
// 	double dep_periapsis = dep_body->atmo_alt + ir_dep_periapsis;
//
//
// 	// Datetime date = {1964, 12, 24, 16, 44};
// 	// double jd_date = convert_date_JD(date);
// 	// DataArray2 *test1 = find_local_peak_array(jd_date, dep_body, arr_body, ir_system, 2700*86400, 2750*86400, 1, 0);
// 	// plot_data2(ir_coord_sys0, test1, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true);
// 	// return;
//
// 	Datetime date = {1959, 11, 14, 7, 17};
// 	double jd_dep = convert_date_JD(date);
// 	double dt0 = 407.663626*86400;
// 	double dt1 = 785.960957*86400;
//
// 	DataArray2 *vinf_array = find_local_peak_array(jd_dep, dep_body, arr_body, ir_system, dt0, dt1, 1, 1);
// 	plot_scatter_data2(ir_coord_sys0, vinf_array, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
// 	return;
//
// 	// DataArray2 *array_ = find_local_peak_array(min_dep+max_depdv, dep_body, arr_body, ir_system, min_dur*86400, max_dur*86400, 1);
// 	// plot_scatter_data2(ir_coord_sys0, array_, CS_AXIS_NUMBER, CS_AXIS_NUMBER, true);
// 	// plot_scatter_data2(ir_coord_sys1, array_, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
// 	// return;
//
//
// 	int num_iterations = (int) target_numdeps;
//
// 	start_time_measurement(&tm);
//
// 	DepartureGroup departure;
// 	departure.dep_body = dep_body;
// 	departure.num_next_groups = 0;
// 	departure.group_cap = 8;
// 	departure.segment_groups = malloc(departure.group_cap * sizeof(SegmentGroup *));
//
// 	// for loop to be exchanged with some sort of boundary check
// 	for(int i = 0; i < 50; i++) {
// 		SegmentGroup *new_group = malloc(sizeof(SegmentGroup));
// 		new_group->dep_body = dep_body;
// 		new_group->arr_body = arr_body;
// 		new_group->num_steps = 0;
// 		new_group->system = ir_system;
// 		new_group->num_next_groups = 0;
// 		new_group->group_cap = 0;
// 		new_group->next = NULL;
// 		new_group->prev = NULL;
// 		new_group->vinf_array = NULL;
// 		set_opposition_conjunction_group_boundary(new_group, i-10, min_dep, max_dep, min_dur, max_dur, false);
//
// 		calc_group_porkchop(new_group, num_iterations, min_dep, max_dep, max_dep+max_dur, min_dur, max_dur, dep_periapsis, max_depdv, tolerance);
// 		if(new_group->num_steps != 0) {
// 			if(departure.num_next_groups == departure.group_cap) {
// 				departure.group_cap *= 2;
// 				SegmentGroup **temp_groups = realloc(departure.segment_groups, departure.group_cap * sizeof(SegmentGroup *));
// 				if(temp_groups) departure.segment_groups = temp_groups;
// 			}
// 			departure.segment_groups[departure.num_next_groups++] = new_group;
// 		} else free(new_group);
// 	}
// 	printf("Number of Departure Groups: %d\n\n", departure.num_next_groups);
//
//
// 	end_time_measurement(&tm, "Porkchopping Departure Groups");
// 	start_time_measurement(&tm);
//
// 	DataArray2 *depdv_boundary = calc_dv_boundary(departure.segment_groups[pcgroup0], num_iterations, min_dep, max_dep, max_dep+max_dur, min_dur, max_dur, dep_periapsis, max_depdv, tolerance/10);
// 	DataArray2 *depdv_lower_boundary = data_array2_create();
// 	DataArray2 *depdv_upper_boundary = data_array2_create();
// 	size_t num_points = data_array2_size(depdv_boundary);
// 	Vector2 *data = data_array2_get_data(depdv_boundary);
//
// 	for(int i = 0; i < num_points; i+=2) {
// 		data_array2_append_new(depdv_lower_boundary, data[i].x, data[i].y);
// 		data_array2_append_new(depdv_upper_boundary, data[i+1].x, data[i+1].y);
// 	}
//
// 	end_time_measurement(&tm, "DV Boundary");
// 	start_time_measurement(&tm);
//
// 	DataArray2 *array = calc_min_vinf_line(departure.segment_groups[pcgroup0], min_dep, max_dep, min_dur, max_dur, dep_periapsis, max_depdv, 1);
//
// 	// DataArray2 *array = data_array2_create();
// 	// int num_steps = 5;
// 	// for(int i = 0; i < num_steps; i++) {
// 	// 	double jd_dep = min_dep + i*(max_dep-min_dep)/num_steps;
// 	// 	Vector2 peak = get_local_peak(jd_dep, dep_body, arr_body, ir_system, min_dur*86400, max_dur*86400, 1, 0);
// 	// 	data_array2_append_new(array, jd_dep, peak.x);
// 	// }
//
//
// 	end_time_measurement(&tm, "Peaks");
// 	print_timing_measurements(tm);
// 	free_timing_measurements(&tm);
//
// 	plot_scatter_data2(ir_coord_sys0, array, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	plot_scatter_data2(ir_coord_sys1, array, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
//
// 	// plot_scatter_data2(ir_coord_sys0, departure.segment_groups[pcgroup0]->upper_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	// plot_scatter_data2(ir_coord_sys0, departure.segment_groups[pcgroup0]->lower_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	// plot_data2(ir_coord_sys0, depdv_lower_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	// plot_data2(ir_coord_sys0, depdv_upper_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	// plot_data2(ir_coord_sys1, depdv_lower_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, true);
// 	// plot_data2(ir_coord_sys1, depdv_upper_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// }
//
//
// G_MODULE_EXPORT void on_calc_ir3() {
// 	TimingMeasurements tm = init_timing_measurements();
// 	char *string;
//
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindepdate));
// 	double min_dep = convert_date_JD(date_from_string(string, DATE_ISO));
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdepdate));
// 	double max_dep = convert_date_JD(date_from_string(string, DATE_ISO));
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_mindur));
// 	double min_dur = strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdur));
// 	double max_dur = strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_tolerance));
// 	double tolerance = strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_numdeps));
// 	double target_numdeps = strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_maxdv));
// 	double max_depdv = strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup0));
// 	int pcgroup0 = (int) strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup1));
// 	int pcgroup1 = (int) strtod(string, NULL);
// 	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_ir_pcgroup2));
// 	int pcgroup2 = (int) strtod(string, NULL);
//
// 	start_time_measurement(&tm);
//
// 	Body *dep_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_depbody))];
// 	Body *arr_body = ir_system->bodies[gtk_combo_box_get_active(GTK_COMBO_BOX(cb_ir_arrbody))];
//
// 	double dep_periapsis = dep_body->atmo_alt + ir_dep_periapsis;
//
// 	int num_iterations = (int) target_numdeps;
//
// 	DepartureGroup departure;
// 	departure.dep_body = dep_body;
// 	departure.num_next_groups = 0;
// 	departure.group_cap = 8;
// 	departure.segment_groups = malloc(departure.group_cap * sizeof(SegmentGroup *));
//
// 	// for loop to be exchanged with some sort of boundary check
// 	for(int i = 0; i < 50; i++) {
// 		SegmentGroup *new_group = malloc(sizeof(SegmentGroup));
// 		new_group->dep_body = dep_body;
// 		new_group->arr_body = arr_body;
// 		new_group->num_steps = 0;
// 		new_group->system = ir_system;
// 		new_group->num_next_groups = 0;
// 		new_group->group_cap = 0;
// 		new_group->next = NULL;
// 		new_group->prev = NULL;
// 		new_group->vinf_array = NULL;
// 		set_opposition_conjunction_group_boundary(new_group, i-10, min_dep, max_dep, min_dur, max_dur, false);
//
// 		// calc_group_porkchop(new_group, num_iterations, min_dep, max_dep, max_dep+max_dur, min_dur, max_dur, dep_periapsis, max_depdv, tolerance);
// 		if(data_array2_get_max(new_group->group_bdr.upper_bdrs[0]).y >= min_dur &&
// 			data_array2_get_min(new_group->group_bdr.lower_bdrs[0]).y <= max_dur) {
// 			if(departure.num_next_groups == departure.group_cap) {
// 				departure.group_cap *= 2;
// 				SegmentGroup **temp_groups = realloc(departure.segment_groups, departure.group_cap * sizeof(SegmentGroup *));
// 				if(temp_groups) departure.segment_groups = temp_groups;
// 			}
// 			departure.segment_groups[departure.num_next_groups++] = new_group;
// 		} else free(new_group);
// 	}
// 	printf("Number of Departure Groups: %d\n\n", departure.num_next_groups);
//
// 	end_time_measurement(&tm, "Porkchopping Departure Groups");
// 	start_time_measurement(&tm);
//
// 	DataArray2 *depdv_boundary = calc_dv_boundary(departure.segment_groups[pcgroup0], num_iterations, min_dep, max_dep, max_dep+max_dur, min_dur, max_dur, dep_periapsis, max_depdv, tolerance/10);
// 	DataArray2 *depdv_lower_boundary = data_array2_create();
// 	DataArray2 *depdv_upper_boundary = data_array2_create();
// 	size_t num_points = data_array2_size(depdv_boundary);
// 	Vector2 *data = data_array2_get_data(depdv_boundary);
//
// 	for(int i = 0; i < num_points; i+=2) {
// 		data_array2_append_new(depdv_lower_boundary, data[i].x, data[i].y);
// 		data_array2_append_new(depdv_upper_boundary, data[i+1].x, data[i+1].y);
// 	}
//
// 	// print_data_array2(depdv_lower_boundary, "date", "dur");
// 	// print_data_array2(depdv_upper_boundary, "date", "dur");
//
//
// 	end_time_measurement(&tm, "DV Boundary");
//
// 	start_time_measurement(&tm);
//
// 	ErrorFuncParams err_func_params = {
// 		.max_error = tolerance/2,
// 		.val_idx = MESH_VAL_VINF
// 	};
//
// 	BoundaryFuncParams bound_func_params = {
// 		.soft_bdr = departure.segment_groups[pcgroup0]->dv_bdr
// 	};
//
// 	double quad_min_dep = min_dep;
// 	double quad_max_dep = max_dep;
// 	double quad_min_dur = min_dur;
// 	double quad_max_dur = max_dur;
// 	double abs_grad = fabs(departure.segment_groups[pcgroup0]->boundary_gradient);
// 	double ratio_dur = (quad_max_dep-quad_min_dep)*abs_grad / (quad_max_dur-quad_min_dur);
// 	double ratio_dep = 1.0/ratio_dur;
//
// 	int min_split = (int) log2(ratio_dur > ratio_dep ? ratio_dur : ratio_dep);
//
//
// 	// printf("%f  %f  %f\n", max_dep-min_dep, max_dur-min_dur, abs_grad);
// 	// printf("%f   %f  %f   %d\n", (max_dep-min_dep)*abs_grad, ratio_dep, ratio_dur, min_split);
//
// 	if(quad_max_dur-quad_min_dur < (quad_max_dep-quad_min_dep)*abs_grad) {
// 		quad_max_dur = (quad_max_dep-quad_min_dep)*abs_grad + quad_min_dur;
// 	} else {
// 		quad_max_dep = (quad_max_dur-quad_min_dur)/abs_grad + quad_min_dep;
// 	}
// 	int max_rf_level_dep = (int) (log2((quad_max_dep-quad_min_dep)/0.0001)) + 1;
// 	int max_rf_level_dur = (int) (log2((quad_max_dur-quad_min_dur)/0.0001)) + 1;
// 	int max_rf_level = max_rf_level_dep > max_rf_level_dur ? max_rf_level_dep : max_rf_level_dur;
//
// 	// printf("%d  %d\n", max_rf_level_dep, max_rf_level_dur);
//
//
// 	QuadPointFunc point_func = {test_, departure.segment_groups[pcgroup0]};
// 	QuadPointPopFunc point_pop_func = {test_populate, departure.segment_groups[pcgroup0]};
// 	QuadBoundsFunc bounds_func = {quad_test_is_in_bounds_function, &bound_func_params};
// 	QuadErrorFunc error_func = {quad_test_abs_error_function, &err_func_params};
//
// 	MeshPoint2 *p00 = point_func.func(quad_min_dep, quad_max_dur, departure.segment_groups[pcgroup0]);
// 	MeshPoint2 *p01 = point_func.func(quad_max_dep, quad_max_dur, departure.segment_groups[pcgroup0]);
// 	MeshPoint2 *p10 = point_func.func(quad_min_dep, quad_min_dur, departure.segment_groups[pcgroup0]);
// 	MeshPoint2 *p11 = point_func.func(quad_max_dep, quad_min_dur, departure.segment_groups[pcgroup0]);
//
// 	// MeshPoint2 *p00 = point_func.func(0, 100, NULL);
// 	// MeshPoint2 *p01 = point_func.func(100, 100, NULL);
// 	// MeshPoint2 *p10 = point_func.func(0, 0, NULL);
// 	// MeshPoint2 *p11 = point_func.func(100, 0, NULL);
// 	Quad *quad = create_quad_from_four_points(NULL, p00, p01, p10, p11, &point_func);
//
//
// 	end_time_measurement(&tm, "Quad generation");
// 	start_time_measurement(&tm);
//
// 	match_to_boundary(quad, &bound_func_params, NULL, 0, max_rf_level+5, false);
//
// 	end_time_measurement(&tm, "Boundary matching");
// 	start_time_measurement(&tm);
//
// 	populate_quad_mesh_points(quad, &point_pop_func);
//
// 	end_time_measurement(&tm, "Populate Quads");
//
// 	start_time_measurement(&tm);
//
// 	int num_split_cycles = 0;
//
// 	for(int i = 0; i < pcgroup1; i++) {
// 		num_split_cycles++;
// 		update_quad_error_flag(quad, min_split+3, max_rf_level, &error_func);
// 		int num_splits = split_quads_with_flag(quad, &point_func);
// 		printf("Number of Splits during cycle %d: %d\n", num_split_cycles, num_splits);
// 		if(num_splits == 0) break;
// 		remove_out_of_bounds_quads(quad, &bounds_func);
// 	}
//
// 	printf("Num Split Cycles: %d\n", num_split_cycles);
//
// 	// printf("To Split: %d\n", update_quad_error_flag(quad, 0, error_func));
// 	printf("Num of Leaves: %d\n", get_quad_leaves(quad, NULL));
// 	end_time_measurement(&tm, "Divide & Conquer");
// 	// start_time_measurement(&tm);
//
// 	Mesh2 *mesh = create_mesh_from_quads(quad);
//
// 	end_time_measurement(&tm, "Creating Mesh");
//
// 	start_time_measurement(&tm);
// 	printf("\n-------\n");
// 	Vector3 min = get_quad_min_values(quad, MESH_VAL_VINF);
// 	Vector3 max = get_quad_max_values(quad, MESH_VAL_VINF);
// 	double num_checks = pcgroup2;
// 	DataArray2 *error_array = data_array2_create();
// 	DataArray3 *all_error_array = data_array3_create();
// 	DataArray1 *all_errors_sorted = data_array1_create();
// 	double err_sum = 0;
//
// 	for(int i = 0; i < num_checks; i++) {
// 		double x = i * (max.x - min.x) / num_checks + min.x;
// 		show_progress("Error Measuring", i, num_checks);
// 		for(int j = 0; j < num_checks; j++) {
// 			double y = j * (max.y - min.y) / num_checks + min.y;
// 			Quad *quad_at_p = get_quad_at_position(quad, vec2(x, y));
// 			if(!quad_at_p) continue;
// 			double interp_val = get_quad_interpolated_value(quad_at_p, vec2(x, y), MESH_VAL_VINF);
//
// 			MeshPoint2 *point = point_func.func(x, y, departure.segment_groups[pcgroup0]);
// 			double val = point->val[MESH_VAL_VINF];
// 			free(point->val);
// 			free(point);
//
// 			data_array3_append_new(all_error_array, x, y, fabs(val - interp_val));
// 			data_array1_insert_new(all_errors_sorted, fabs(val - interp_val));
// 			err_sum += fabs(val - interp_val);
// 			if(fabs(val - interp_val) > tolerance) {
// 				// print_date(convert_JD_date(x, DATE_ISO), 0);
// 				// printf("   %f  %f\n", y, fabs(val-interp_val));
// 				data_array2_append_new(error_array, x, y);
// 			}
// 		}
// 	}
// 	show_progress("Quad Error Measuring", 1, 1);
// 	printf("\n--\n");
//
// 	// print_data_array1(all_errors_sorted, "error");
// 	size_t num_err = data_array1_size(all_errors_sorted);
// 	double *err = data_array1_get_data(all_errors_sorted);
//
// 	printf("Min: %f\nQ1: %f\nMedian: %f\nQ3: %f\nMax: %f\nAvg: %f\n",
// 	       err[0], err[1 * num_err / 4], err[2 * num_err / 4], err[3 * num_err / 4], err[num_err - 1],
// 	       err_sum / (double) num_err);
//
// 	printf("Error Ratio: %.4f %%   (%lu/%lu)\n", (double) data_array2_size(error_array) / (double) num_err * 100,
// 	       data_array2_size(error_array), num_err);
//
//
// 	data_array3_free(all_error_array);
// 	data_array1_free(all_errors_sorted);
// 	end_time_measurement(&tm, "Quad Error Measuring");
//
// 	start_time_measurement(&tm);
// 	printf("\n-------\n");
// 	min = get_quad_min_values(quad, MESH_VAL_VINF);
// 	max = get_quad_max_values(quad, MESH_VAL_VINF);
// 	num_checks = pcgroup2;
// 	error_array = data_array2_create();
// 	all_error_array = data_array3_create();
// 	all_errors_sorted = data_array1_create();
// 	err_sum = 0;
//
// 	for(int i = 0; i < num_checks; i++) {
// 		double x = i * (max.x - min.x) / num_checks + min.x;
// 		show_progress("Error Measuring", i, num_checks);
// 		for(int j = 0; j < num_checks; j++) {
// 			double y = j * (max.y - min.y) / num_checks + min.y;
// 			MeshTriangle2 *triangle = get_mesh_triangle_at_position(mesh, vec2(x, y));
// 			if(!triangle) continue;
// 			Vector3 p0 = vec3(triangle->points[0]->pos.x, triangle->points[0]->pos.y, triangle->points[0]->val[MESH_VAL_VINF]);
// 			Vector3 p1 = vec3(triangle->points[1]->pos.x, triangle->points[1]->pos.y, triangle->points[1]->val[MESH_VAL_VINF]);
// 			Vector3 p2 = vec3(triangle->points[2]->pos.x, triangle->points[2]->pos.y, triangle->points[2]->val[MESH_VAL_VINF]);
// 			double interp_val = get_triangle_interpolated_value(p0, p1, p2, vec2(x, y));
//
// 			MeshPoint2 *point = point_func.func(x, y, departure.segment_groups[pcgroup0]);
// 			double val = point->val[MESH_VAL_VINF];
// 			free(point->val);
// 			free(point);
//
// 			data_array3_append_new(all_error_array, x, y, fabs(val - interp_val));
// 			data_array1_insert_new(all_errors_sorted, fabs(val - interp_val));
// 			err_sum += fabs(val - interp_val);
// 			if(fabs(val - interp_val) > tolerance) {
// 				// print_date(convert_JD_date(x, DATE_ISO), 0);
// 				// printf("   %f  %f\n", y, fabs(val-interp_val));
// 				data_array2_append_new(error_array, x, y);
// 			}
// 		}
// 	}
// 	show_progress("Mesh Error Measuring", 1, 1);
// 	printf("\n--\n");
//
// 	// print_data_array1(all_errors_sorted, "error");
// 	num_err = data_array1_size(all_errors_sorted);
// 	err = data_array1_get_data(all_errors_sorted);
//
// 	printf("Min: %f\nQ1: %f\nMedian: %f\nQ3: %f\nMax: %f\nAvg: %f\n",
// 	       err[0], err[1 * num_err / 4], err[2 * num_err / 4], err[3 * num_err / 4], err[num_err - 1],
// 	       err_sum / (double) num_err);
//
// 	printf("Error Ratio: %.4f %%   (%lu/%lu)\n", (double) data_array2_size(error_array) / (double) num_err * 100,
// 	       data_array2_size(error_array), num_err);
//
//
// 	data_array3_free(all_error_array);
// 	data_array1_free(all_errors_sorted);
// 	end_time_measurement(&tm, "Mesh Error Measuring");
//
// 	// attach_quad_to_coordinate_system(ir_coord_sys0, quad, CS_PLOT_TYPE_QUAD_DEBUG, CS_AXIS_DATE, CS_AXIS_NUMBER, TRUE, MESH_VAL_VINF, TRUE);
// 	attach_quad_to_coordinate_system(ir_coord_sys1, quad, CS_PLOT_TYPE_QUAD_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, FALSE, MESH_VAL_VINF, TRUE);
// 	// attach_mesh_to_coordinate_system(ir_coord_sys1, mesh, CS_PLOT_TYPE_MESH_TRIANGLE_DEBUG, CS_AXIS_DATE, CS_AXIS_NUMBER, TRUE, MESH_VAL_VINF, TRUE);
// 	attach_mesh_to_coordinate_system(ir_coord_sys0, mesh, CS_PLOT_TYPE_MESH_INTERPOLATION, CS_AXIS_DATE, CS_AXIS_NUMBER, CS_AXIS_NUMBER, FALSE, MESH_VAL_VINF, TRUE);
// 	// plot_data2(ir_coord_sys0, line, CS_AXIS_NUMBER, CS_AXIS_NUMBER, false);
// 	plot_data2(ir_coord_sys0, departure.segment_groups[pcgroup0]->group_bdr.upper_bdrs[0], CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	plot_data2(ir_coord_sys0, departure.segment_groups[pcgroup0]->group_bdr.lower_bdrs[0], CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	plot_data2(ir_coord_sys0, depdv_lower_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	plot_data2(ir_coord_sys0, depdv_upper_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	plot_data2(ir_coord_sys1, depdv_lower_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	plot_data2(ir_coord_sys1, depdv_upper_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	// scatter_data2(ir_coord_sys0, error_array, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	// plot_scatter_data2(ir_coord_sys1, departure.segment_groups[pcgroup0]->upper_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	// plot_scatter_data2(ir_coord_sys1, departure.segment_groups[pcgroup0]->lower_boundary, CS_AXIS_DATE, CS_AXIS_NUMBER, false);
// 	print_timing_measurements(tm);
// 	free_timing_measurements(&tm);
// }