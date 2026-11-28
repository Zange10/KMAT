#include "porkchop_analyzer.h"
#include "porkchop_analyzer_tools.h"
#include "gui/gui_tools/porkchop_diagram.h"
#include "gui/drawing.h"
#include "gui/gui_manager.h"
#include "gui/css_loader.h"
#include "gui/settings.h"
#include "tools/file_io.h"
#include "gui/info_win_manager.h"

#include <string.h>
#include <locale.h>
#include <math.h>

#include "orbitlib_fileio.h"
#include "gui/gui_tools/coordinate_system.h"
#include "orbit_calculator/itin_print_tool.h"

struct {
	int num_deps, num_itins;
	ItinFileHeaderData file_header_data;
	Itin_Calc_Data calc_data;
} pa_params;

struct {
	PorkchopAnalyzerPoint **all;
	PorkchopAnalyzerPoint **fb_dv;
	PorkchopAnalyzerPoint **capcirc_dv;
	PorkchopAnalyzerPoint **curr;
} pa_points;

struct ItinStep **pa_departures;
int pa_num_groups = 0;
PorkchopGroup *pa_groups;
bool *pa_body_show_status;
double pa_curr_t = 0;
CelestSystem *pa_system;
struct ItinStep *pa_curr_transfer;
PorkchopAnalyzerPoint *pa_curr_point;


double pa_min_vals[6], pa_max_vals[6];

enum PaMinMaxType {PA_DEP, PA_ARR, PA_DUR, PA_TOTDV, PA_DEPDV, PA_SATDV};

double pa_dep_periapsis = 50e3;
double pa_arr_periapsis = 50e3;

// Screen *pa_porkchop_screen;
PorkchopDiagram *pa_porkchop_diagram;
Camera *pa_itin_preview_camera;

GObject *tf_pa_min_feedback[6];
GObject *tf_pa_max_feedback[6];
GObject *lb_pa_tfdate;
GObject *lb_pa_tfbody;
GObject *lb_pa_transfer_dv;
GObject *lb_pa_total_dv;
GObject *lb_pa_periapsis;
GObject *st_pa_step_group_selector;
GObject *vp_pa_groups;
GtkWidget *grid_pa_groups;
GObject *da_pa_porkchop, *da_pa_preview;

void update_pa(bool reset_pc_bdrs);
void pa_update_preview();
void on_pa_screen_scroll(GtkWidget *widget, GdkEventScroll *event, gpointer *ptr);
void on_pa_screen_resize(GtkWidget *widget, cairo_t *cr, gpointer *ptr);
void on_pa_screen_mouse_move(GtkWidget *widget, GdkEventButton *event, gpointer *ptr);
void pa_update_selected_porkchop_itin(PorkchopAnalyzerPoint *point);


void init_porkchop_analyzer(GtkBuilder *builder) {
	// pa_analysis_params.num_deps = 0;
	pa_departures = NULL;
	pa_curr_transfer = NULL;
	pa_curr_point = NULL;
	da_pa_porkchop = gtk_builder_get_object(builder, "da_pa_porkchop");
	da_pa_preview = gtk_builder_get_object(builder, "da_pa_preview");
	tf_pa_min_feedback[PA_DEP] = gtk_builder_get_object(builder, "tf_pa_min_depdate");
	tf_pa_min_feedback[PA_ARR] = gtk_builder_get_object(builder, "tf_pa_min_arrdate");
	tf_pa_min_feedback[PA_DUR] = gtk_builder_get_object(builder, "tf_pa_min_dur");
	tf_pa_min_feedback[PA_TOTDV] = gtk_builder_get_object(builder, "tf_pa_min_totdv");
	tf_pa_min_feedback[PA_DEPDV] = gtk_builder_get_object(builder, "tf_pa_min_depdv");
	tf_pa_min_feedback[PA_SATDV] = gtk_builder_get_object(builder, "tf_pa_min_satdv");
	tf_pa_max_feedback[PA_DEP] = gtk_builder_get_object(builder, "tf_pa_max_depdate");
	tf_pa_max_feedback[PA_ARR] = gtk_builder_get_object(builder, "tf_pa_max_arrdate");
	tf_pa_max_feedback[PA_DUR] = gtk_builder_get_object(builder, "tf_pa_max_dur");
	tf_pa_max_feedback[PA_TOTDV] = gtk_builder_get_object(builder, "tf_pa_max_totdv");
	tf_pa_max_feedback[PA_DEPDV] = gtk_builder_get_object(builder, "tf_pa_max_depdv");
	tf_pa_max_feedback[PA_SATDV] = gtk_builder_get_object(builder, "tf_pa_max_satdv");
	lb_pa_tfdate = gtk_builder_get_object(builder, "lb_pa_tfdate");
	lb_pa_tfbody = gtk_builder_get_object(builder, "lb_pa_tfbody");
	lb_pa_transfer_dv = gtk_builder_get_object(builder, "lb_pa_transfer_dv");
	lb_pa_total_dv = gtk_builder_get_object(builder, "lb_pa_total_dv");
	lb_pa_periapsis = gtk_builder_get_object(builder, "lb_pa_periapsis");
	st_pa_step_group_selector = gtk_builder_get_object(builder, "st_pa_step_group_selector");
	vp_pa_groups = gtk_builder_get_object(builder, "vp_pa_groups");

	pa_porkchop_diagram = new_porkchop_diagram(GTK_WIDGET(da_pa_porkchop), &pa_update_selected_porkchop_itin, &pa_curr_transfer);
	pa_itin_preview_camera = new_camera(GTK_WIDGET(da_pa_preview), &on_pa_screen_resize, &on_enable_camera_rotation, &on_disable_camera_rotation, &on_pa_screen_mouse_move, &on_pa_screen_scroll);

	pa_system = NULL;
}

void pa_update_selected_porkchop_itin(PorkchopAnalyzerPoint *point) {
	if(!point) return;
	if(pa_curr_transfer) free_itinerary(get_first(pa_curr_transfer));

	// TODO: current group == new group
	bool eq_groups = false;
	int step_shift = 0;
	if(pa_curr_point && pa_curr_point->group == point->group) {
		struct ItinStep *ptr = pa_curr_point->data.arrival;
		while(ptr && ptr->t != pa_curr_transfer->t) {
			step_shift++; ptr = ptr->prev;
		}
	}
	pa_curr_point = point;
	pa_curr_transfer = create_itin_copy_from_arrival(point->data.arrival);
	for(int i = 0; i < step_shift; i++) pa_curr_transfer = pa_curr_transfer->prev;
	pa_curr_t = pa_curr_transfer->t;
	camera_zoom_to_fit_itinerary(pa_itin_preview_camera, pa_curr_transfer);
	pa_update_preview();
}

void update_best_itin() {
	if(!pa_points.curr) return;
	PorkchopAnalyzerPoint *point = NULL;
	for(int i = 0; i < pa_params.num_itins; i++) {
		if(pa_points.curr[i]->inside_filter && pa_points.curr[i]->group->show) {
			point = pa_points.curr[i];
			break;
		}
	}

	if(!point) {
		if(pa_curr_transfer) free_itinerary(get_first(pa_curr_transfer));
		pa_curr_transfer = NULL;
		pa_curr_point = NULL;
		return;
	}

	pa_update_selected_porkchop_itin(point);
}


// ITINERARY PREVIEW AND PORKCHOP CALLBACKS -----------------------------------------------
void pa_update_body_show_status() {
	if(pa_system == NULL) return;
	struct ItinStep *step = get_last(pa_curr_transfer);
	for(int i = 0; i < pa_system->num_bodies; i++) pa_body_show_status[i] = false;
	if(step == NULL) return;
	while(step != NULL) {
		if(step->body != NULL) pa_body_show_status[get_body_system_id(step->body,pa_system)] = true;
		step = step->prev;
	}
}

void update_pa_itinerary_preview() {
	clear_camera_screen(pa_itin_preview_camera);

	if(pa_system == NULL) return;
	pa_update_body_show_status();

	// Sun
	draw_body(pa_itin_preview_camera, pa_system, pa_system->cb, pa_curr_t);
	// Planets
	for(int i = 0; i < pa_system->num_bodies; i++) {
		if(!pa_body_show_status[i]) continue;
		draw_body_w_orbit(pa_itin_preview_camera, pa_system, pa_system->bodies[i], pa_curr_t);
	}
	// Transfers
	if(pa_curr_transfer != NULL) draw_itinerary(pa_itin_preview_camera, pa_system, pa_curr_transfer, pa_curr_t);

	draw_camera_image(pa_itin_preview_camera);
}

void on_pa_screen_scroll(GtkWidget *widget, GdkEventScroll *event, gpointer *ptr) {
	if((Camera*)ptr == pa_itin_preview_camera) {
		on_camera_zoom(widget, event, pa_itin_preview_camera);
		update_pa_itinerary_preview();
	}
}

void on_pa_screen_resize(GtkWidget *widget, cairo_t *cr, gpointer *ptr) {
	if((Camera*)ptr == pa_itin_preview_camera) {
		resize_camera_screen(pa_itin_preview_camera);
		update_pa_itinerary_preview();
	}
}

void on_pa_screen_mouse_move(GtkWidget *widget, GdkEventButton *event, gpointer *ptr) {
	if((Camera*)ptr == pa_itin_preview_camera && pa_itin_preview_camera->rotation_sensitive) {
		on_camera_rotate(pa_itin_preview_camera, event);
		resize_camera_screen(pa_itin_preview_camera);
		update_pa_itinerary_preview();
	}
}

// -------------------------------------------------------------------------------------


void pa_change_date_system(DateSystem old_date_system, DateSystem new_date_system) {
	change_text_field_date_system(tf_pa_min_feedback[PA_DEP], old_date_system, new_date_system);
	change_text_field_date_system(tf_pa_max_feedback[PA_DEP], old_date_system, new_date_system);
	change_text_field_date_system(tf_pa_min_feedback[PA_ARR], old_date_system, new_date_system);
	change_text_field_date_system(tf_pa_max_feedback[PA_ARR], old_date_system, new_date_system);
	if(pa_curr_transfer != NULL) change_label_date_system(lb_pa_tfdate, old_date_system, new_date_system);
	else if(new_date_system.date_type == DATE_ISO) gtk_label_set_text(GTK_LABEL(lb_pa_tfdate), "0000-00-00");
	else gtk_label_set_text(GTK_LABEL(lb_pa_tfdate), "0000-000");
	update_pa(true);
}

double calc_step_dv_pa(struct ItinStep *step) {
	if(step == NULL || (step->prev == NULL && step->next == NULL)) return 0;
	if(step->body == NULL) {
		if(step->next == NULL || step->next[0]->next == NULL || step->prev == NULL)
			return 0;
		return mag_vec3(subtract_vec3(step->v_arr, step->next[0]->v_dep));
	} else if(step->prev == NULL) {
		double vinf = mag_vec3(subtract_vec3(step->next[0]->v_dep, step->v_body));
		return dv_circ(step->body, altatmo2radius(step->body, pa_dep_periapsis), vinf);
	} else if(step->next == NULL) {
		if(pa_porkchop_diagram->arr_type == TF_FLYBY) return 0;
		double vinf = mag_vec3(subtract_vec3(step->v_arr, step->v_body));
		if(pa_porkchop_diagram->arr_type == TF_CAPTURE) return dv_capture(step->body, altatmo2radius(step->body, pa_arr_periapsis), vinf);
		else if(pa_porkchop_diagram->arr_type == TF_CIRC) return dv_circ(step->body, altatmo2radius(step->body, pa_arr_periapsis), vinf);
	}
	return 0;
}

double calc_total_dv_pa() {
	if(pa_curr_point == NULL) return 0;
	double dv = 0;
	struct ItinStep *step = pa_curr_point->data.arrival;
	while(step != NULL) {
		dv += calc_step_dv_pa(step);
		step = step->prev;
	}
	return dv;
}

double calc_periapsis_height_pa() {
	if(pa_curr_transfer->body == NULL) return -1e20;
	if(pa_curr_transfer->next == NULL || pa_curr_transfer->prev == NULL) return -1e20;
	double rp = get_flyby_periapsis(pa_curr_transfer->v_arr, pa_curr_transfer->next[0]->v_dep, pa_curr_transfer->v_body, pa_curr_transfer->body);
	return (rp-pa_curr_transfer->body->radius)*1e-3;
}

void free_all_porkchop_analyzer_itins() {
	if(pa_departures) {
		for(int i = 0; i < pa_params.num_deps; i++) free_itinerary(pa_departures[i]);
		free(pa_departures);
		pa_departures = NULL;
	}

	if(pa_points.all) {
		for(int i = 0; i < pa_params.num_itins; i++) free(pa_points.all[i]);
		free(pa_points.all);
		pa_points.all = NULL;
	}
	if(pa_points.fb_dv) free(pa_points.fb_dv);
	pa_points.fb_dv = NULL;
	if(pa_points.capcirc_dv) free(pa_points.capcirc_dv);
	pa_points.capcirc_dv = NULL;
	pa_curr_point = NULL;

	if(pa_groups) {
		for(int i = 0; i < pa_num_groups; i++) {
			free(pa_groups[i].points);
		}
		free(pa_groups);
		pa_groups = NULL;
	}

	if(pa_curr_transfer != NULL) free_itinerary(get_first(pa_curr_transfer));
	pa_curr_transfer = NULL;
	if(!is_available_system(pa_system)) free_celestial_system(pa_system);
	pa_system = NULL;

	if(pa_body_show_status) free(pa_body_show_status);
	pa_body_show_status = NULL;

	if(pa_params.num_deps > 0 && pa_params.file_header_data.file_type > 2) {
		if(pa_params.calc_data.seq_info.to_target.type == ITIN_SEQ_INFO_TO_TARGET) free(pa_params.calc_data.seq_info.to_target.flyby_bodies);
		if(pa_params.calc_data.seq_info.spec_seq.type == ITIN_SEQ_INFO_SPEC_SEQ) free(pa_params.calc_data.seq_info.spec_seq.bodies);
	}
	pa_params.num_deps = 0;
	pa_params.num_itins = 0;
}

void pa_update_preview() {
	update_pa_itinerary_preview();

	if(pa_curr_transfer == NULL) {
		char date0_string[10];
		date_to_string((Datetime) {.date_system=get_settings_datetime_system()}, date0_string, 0);
		gtk_label_set_label(GTK_LABEL(lb_pa_tfdate), date0_string);
		gtk_label_set_label(GTK_LABEL(lb_pa_tfbody), "Planet");
	} else {
		Datetime date = convert_JD_date(seconds2epoch(pa_curr_t, pa_system->ut0, get_settings_datetime_system()), get_settings_datetime_system());
		char date_string[10];
		date_to_string(date, date_string, 0);
		gtk_label_set_label(GTK_LABEL(lb_pa_tfdate), date_string);
		if(pa_curr_transfer->body != NULL) gtk_label_set_label(GTK_LABEL(lb_pa_tfbody), pa_curr_transfer->body->name);
		else gtk_label_set_label(GTK_LABEL(lb_pa_tfbody), "Deep-Space Man");
		char s_dv[20];
		sprintf(s_dv, "%6.0f m/s", calc_step_dv_pa(pa_curr_transfer));
		gtk_label_set_label(GTK_LABEL(lb_pa_transfer_dv), s_dv);
		sprintf(s_dv, "%6.0f m/s", calc_total_dv_pa());
		gtk_label_set_label(GTK_LABEL(lb_pa_total_dv), s_dv);
		double h = calc_periapsis_height_pa();
		if(pa_curr_transfer->body != NULL && h > -pa_curr_transfer->body->radius*1e-3)
			sprintf(s_dv, "%.0f km", h);
		else sprintf(s_dv, "- km");
		gtk_label_set_label(GTK_LABEL(lb_pa_periapsis), s_dv);
	}
}

void reset_min_max_feedback(int take_hidden_group_into_account) {
	if(pa_params.num_itins == 0) return;
	int cap = pa_porkchop_diagram->arr_type == TF_CAPTURE, circ = pa_porkchop_diagram->arr_type == TF_CIRC;

	PorkchopAnalyzerPoint **points = pa_points.curr;
	int first_show_idx = 0;
	while(!take_hidden_group_into_account && (!points[first_show_idx]->group->show || !points[first_show_idx]->inside_filter)) {
		first_show_idx++;
		if(first_show_idx == pa_params.num_itins) return;
	}
	struct PorkchopPoint pp = points[first_show_idx]->data;

	double min[6] = {
			/* depdate	*/ pp.dep_date,
			/* arrdate	*/ pp.dep_date+pp.dur,
			/* duration	*/ pp.dur,
			/* total dv	*/ pp.dv_dep + pp.dv_dsm + pp.dv_arr_cap*cap + pp.dv_arr_circ*circ,
			/* dep dv	*/ pp.dv_dep,
			/* sat dv	*/ pp.dv_dsm + pp.dv_arr_cap*cap + pp.dv_arr_circ*circ,
	};
	double max[6] = {
			/* depdate	*/ pp.dep_date,
			/* arrdate	*/ pp.dep_date+pp.dur,
			/* duration	*/ pp.dur,
			/* total dv	*/ pp.dv_dep + pp.dv_dsm + pp.dv_arr_cap*cap + pp.dv_arr_circ*circ,
			/* dep dv	*/ pp.dv_dep,
			/* sat dv	*/ pp.dv_dsm + pp.dv_arr_cap*cap + pp.dv_arr_circ*circ,
	};
	double dep_dv, sat_dv, tot_dv, dep_t, arr_t, dur;

	for(int i = first_show_idx+1; i < pa_params.num_itins; i++) {
		if(!take_hidden_group_into_account && (!points[i]->group->show || !points[i]->inside_filter)) continue;
		pp = points[i]->data;
		dep_dv = pp.dv_dep;
		sat_dv = pp.dv_dsm + pp.dv_arr_cap*cap + pp.dv_arr_circ*circ;
		tot_dv = dep_dv + sat_dv;
		dep_t = pp.dep_date;
		dur = pp.dur;
		arr_t = dep_t + dur;
		
		int j = 0;
		
		if(dep_t < min[j]) min[j] = dep_t;
		else if(dep_t > max[j]) max[j] = dep_t;
		j++;
		if(arr_t < min[j]) min[j] = arr_t;
		else if(arr_t > max[j]) max[j] = arr_t;
		j++;
		if(dur < min[j]) min[j] = dur;
		else if(dur > max[j]) max[j] = dur;
		j++;
		if(tot_dv < min[j]) min[j] = tot_dv;
		else if(tot_dv > max[j]) max[j] = tot_dv;
		j++;
		if(dep_dv < min[j]) min[j] = dep_dv;
		else if(dep_dv > max[j]) max[j] = dep_dv;
		j++;
		if(sat_dv < min[j]) min[j] = sat_dv;
		else if(sat_dv > max[j]) max[j] = sat_dv;
	}

	char string[20];
	DateSystem date_system = get_settings_datetime_system();
	date_to_string(convert_JD_date(seconds2epoch(min[PA_DEP], pa_system->ut0, date_system), date_system), string, 0);
	gtk_entry_set_text(GTK_ENTRY(tf_pa_min_feedback[PA_DEP]), string);
	date_to_string(convert_JD_date(seconds2epoch(min[PA_ARR], pa_system->ut0, date_system), date_system), string, 0);
	gtk_entry_set_text(GTK_ENTRY(tf_pa_min_feedback[PA_ARR]), string);
	sprintf(string, "%.0f", min[PA_DUR]/secs_per_day(date_system));
	gtk_entry_set_text(GTK_ENTRY(tf_pa_min_feedback[PA_DUR]), string);

	for(int i = 3; i < 6; i++) {
		sprintf(string, "%.2f", min[i]);
		gtk_entry_set_text(GTK_ENTRY(tf_pa_min_feedback[i]), string);
	}

	date_to_string(convert_JD_date(seconds2epoch(max[PA_DEP], pa_system->ut0, date_system), date_system), string, 0);
	gtk_entry_set_text(GTK_ENTRY(tf_pa_max_feedback[PA_DEP]), string);
	date_to_string(convert_JD_date(seconds2epoch(max[PA_ARR], pa_system->ut0, date_system), date_system), string, 0);
	gtk_entry_set_text(GTK_ENTRY(tf_pa_max_feedback[PA_ARR]), string);
	sprintf(string, "%.0f", max[PA_DUR]/secs_per_day(date_system));
	gtk_entry_set_text(GTK_ENTRY(tf_pa_max_feedback[PA_DUR]), string);

	for(int i = 3; i < 6; i++) {
		sprintf(string, "%.2f", max[i]);
		gtk_entry_set_text(GTK_ENTRY(tf_pa_max_feedback[i]), string);
	}

	for(int i = 0; i < 6; i++) pa_min_vals[i] = min[i];
	for(int i = 0; i < 6; i++) pa_max_vals[i] = max[i];
}

G_MODULE_EXPORT void on_pa_switch_y_axis_type(GtkWidget* widget, gpointer data) {
	pa_porkchop_diagram->y_axis_type = pa_porkchop_diagram->y_axis_type != PC_YAXIS_DUR ? PC_YAXIS_DUR : PC_YAXIS_ARRDATE;
	update_pa(false);
}

G_MODULE_EXPORT void on_change_itin_group_visibility(GtkWidget* widget, gpointer data) {
	PorkchopGroup *group = data;  // Cast data back to group struct
	bool visibility = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget));
	group->show = visibility;
	update_best_itin();
	update_pa(false);
}

G_MODULE_EXPORT void on_show_only_itin_group(GtkWidget* widget, gpointer data) {
	PorkchopGroup *group = data;  // Cast data back to group struct

	const char *label = gtk_button_get_label(GTK_BUTTON(widget));
	if(g_strcmp0(label, "All") == 0) {
		for(int i = 0; i < pa_num_groups; i++) {
			pa_groups[i].show = true;
		}
	} else {
		for(int i = 0; i < pa_num_groups; i++) {
			pa_groups[i].show = &pa_groups[i] == group;
		}
	}
	update_best_itin();
	update_pa(false);
}

void update_group_overview() {
	int num_cols = 3;

	// Remove grid if exists
	if (grid_pa_groups != NULL && GTK_WIDGET(vp_pa_groups) == gtk_widget_get_parent(grid_pa_groups)) {
		gtk_container_remove(GTK_CONTAINER(vp_pa_groups), grid_pa_groups);
	}

	grid_pa_groups = gtk_grid_new();
	GtkWidget *separator;


	int num_show_groups = 0;
	for(int i = 0; i < pa_num_groups; i++) {
		if(pa_groups[i].has_itin_inside_filter && pa_groups[i].show) num_show_groups++;
	}

	for (int col = 0; col < num_cols; col++) {
		// Create a horizontal separator line (optional)
		if(col > 0) {
			separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
			gtk_grid_attach(GTK_GRID(grid_pa_groups), separator, col * 2, 1, 1, 1);
		}

		char label_text[20];
		int req_width;
		switch(col) {
			case 0: sprintf(label_text, "Only"); req_width = 50; break;
			case 1: sprintf(label_text, "Show"); req_width = 50; break;
			case 2: sprintf(label_text, "Itinerary"); req_width = -1; break;
			default:sprintf(label_text, ""); req_width = 50; break;
		}

		// Create a GtkLabel
		GtkWidget *label = gtk_label_new(label_text);
		// width request
		gtk_widget_set_size_request(GTK_WIDGET(label), req_width, -1);
		// set css class
		set_css_class_for_widget(GTK_WIDGET(label), "pag-header");

		// Set the label in the grid at the specified row and column
		gtk_grid_attach(GTK_GRID(grid_pa_groups), label, col*2+1, 1, 1, 1);
		gtk_widget_set_halign(label, GTK_ALIGN_START);
	}

	// Create labels and buttons and add them to the grid
	for (int group_idx = 0; group_idx < pa_num_groups; group_idx++) {
		if(!pa_groups[group_idx].has_itin_inside_filter) continue;
		int row = group_idx*2+3;
		
		char widget_text[100];
		char tooltip_text[255];
		sprintf(widget_text, "");
		sprintf(tooltip_text, "");

		for(int step_idx = 0; step_idx < pa_groups[group_idx].num_steps; step_idx++) {
			struct ItinStep *ptr = pa_groups[group_idx].points[0]->data.arrival;
			for(int k = 0; k < pa_groups[group_idx].num_steps - step_idx - 1; k++) ptr = ptr->prev;
			if(step_idx != 0) {
				sprintf(widget_text, "%s - ", widget_text);
				sprintf(tooltip_text, "%s - ", tooltip_text);
			}
			if(ptr->body != NULL) {
				sprintf(widget_text, "%s%d", widget_text, get_body_system_id(ptr->body, pa_system) + 1);
				sprintf(tooltip_text, "%s%s", tooltip_text, ptr->body->name);
			} else
				sprintf(widget_text, "%sDSB", widget_text);
		}

		for (int j = 0; j < num_cols; j++) {
			int col = j*2+1;
			GtkWidget *widget;
			switch(j) {
				case 0:
					// Create a show group check button
					if(num_show_groups == 1 && pa_groups[group_idx].show && pa_groups[group_idx].has_itin_inside_filter) {
						widget = gtk_button_new_with_label("All");
					} else {
						widget = gtk_button_new_with_label("O");
					}
					gtk_widget_set_size_request(widget, 30, 5);
					gtk_widget_set_valign(widget, GTK_ALIGN_START);
					gtk_widget_set_halign(widget, GTK_ALIGN_CENTER);
					g_signal_connect(widget, "clicked", G_CALLBACK(on_show_only_itin_group), &(pa_groups[group_idx]));
					gtk_widget_set_tooltip_text(widget, tooltip_text);
					set_css_class_for_widget(GTK_WIDGET(widget), "pag-group-show-only");
					break;
				case 1:
					// Create a show group check button
					widget = gtk_check_button_new();
					gtk_widget_set_halign(widget, GTK_ALIGN_CENTER);
					gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(widget), pa_groups[group_idx].show);
					g_signal_connect(widget, "clicked", G_CALLBACK(on_change_itin_group_visibility), &(pa_groups[group_idx]));
					pa_groups[group_idx].cb_pa_show_group = widget;
					gtk_widget_set_tooltip_text(widget, tooltip_text);
					break;
				case 2:
					// Create itinerary group label
					widget = gtk_label_new(widget_text);
					gtk_widget_set_tooltip_text(widget, tooltip_text);
					gtk_widget_set_halign(widget, GTK_ALIGN_START);
					// set css class
					set_css_class_for_widget(GTK_WIDGET(widget), "pag-group-itin");
					break;
				default:
					sprintf(widget_text, "");
					widget = gtk_label_new(widget_text);
					break;
			}

			// Set the label in the grid at the specified row and column
			gtk_grid_attach(GTK_GRID(grid_pa_groups), widget, col, row, 1, 1);

			// Create a horizontal separator line (optional)
			if(col > 1) {
				separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
				gtk_grid_attach(GTK_GRID(grid_pa_groups), separator, col - 1, row, 1, 1);
			}
		}
	}
	gtk_container_add (GTK_CONTAINER (vp_pa_groups), grid_pa_groups);
	gtk_widget_show_all(GTK_WIDGET(vp_pa_groups));
}

// Comparison function for group qsort
int compare_by_count(const void *a, const void *b) {
	const PorkchopGroup *groupA = a, *groupB = b;
	return groupB->count - groupA->count;
}

bool is_itin_part_of_group(struct ItinStep *arrival, PorkchopGroup group) {
	struct ItinStep *ptr = arrival, *group_ptr = group.points[0]->data.arrival;

	while(group_ptr != NULL) {
		if(ptr == NULL) return false;
		if(ptr->body != group_ptr->body) return false;
		if(ptr->prev == NULL && group_ptr->prev == NULL) return true;
		group_ptr = group_ptr->prev;
		ptr = ptr->prev;
	}

	return false;
}

void create_new_porkchop_group(PorkchopAnalyzerPoint *point, int *max_num_groups) {
	if(pa_num_groups >= *max_num_groups) {
		*max_num_groups *= 2;
		PorkchopGroup *temp = realloc(pa_groups, *max_num_groups * sizeof(PorkchopGroup));
		if(temp != NULL) pa_groups = temp;
		else {
			printf("Problem reallocating Porkchop Groups!!!\n");
			pa_num_groups--;
		}
	}
	pa_groups[pa_num_groups].points = malloc(sizeof(PorkchopAnalyzerPoint *));
	pa_groups[pa_num_groups].points[0] = point;
	pa_groups[pa_num_groups].count = 1;
	pa_groups[pa_num_groups].num_steps = 1;
	pa_groups[pa_num_groups].show = true;
	pa_groups[pa_num_groups].has_itin_inside_filter = true;
	pa_groups[pa_num_groups].cb_pa_show_group = NULL;
	struct ItinStep *ptr = point->data.arrival;
	while(ptr->prev != NULL) {ptr = ptr->prev; pa_groups[pa_num_groups].num_steps++;}
	pa_num_groups++;
}

void initialize_itinerary_groups() {
	int max_num_groups = 8;
	pa_groups = malloc(max_num_groups * sizeof(PorkchopGroup));
	pa_num_groups = 0;
	int *group_idx = calloc(pa_params.num_itins, sizeof(int));

	for(int i = 0; i < pa_params.num_itins; i++) {
		bool is_part_of_a_group = false;
		for(int j = 0; j < pa_num_groups; j++) {
			if(is_itin_part_of_group(pa_points.all[i]->data.arrival, pa_groups[j])) {
				is_part_of_a_group = true;
				pa_groups[j].count++;
				group_idx[i] = j;
				break;
			}
		}
		if(!is_part_of_a_group) {
			create_new_porkchop_group(pa_points.all[i], &max_num_groups);
			group_idx[i] = pa_num_groups-1;
		}
	}

	for(int i = 0; i < pa_num_groups; i++) {
		free(pa_groups[i].points);
		pa_groups[i].points = malloc(pa_groups[i].count * sizeof(PorkchopAnalyzerPoint *));
		pa_groups[i].count = 0;
	}
	for(int i = 0; i < pa_params.num_itins; i++) {
		PorkchopGroup *group = &pa_groups[group_idx[i]];
		group->points[group->count++] = pa_points.all[i];
	}
	free(group_idx);
	qsort(pa_groups, pa_num_groups, sizeof(PorkchopGroup), compare_by_count);
	for(int i = 0; i < pa_num_groups; i++) {
		for(int j = 0; j < pa_groups[i].count; j++) {
			pa_groups[i].points[j]->group = &pa_groups[i];	// needs to come after groups are sorted
		}
	}
	update_group_overview();
}

G_MODULE_EXPORT void on_load_itineraries(GtkWidget* widget, gpointer data) {
	char filepath[255];
	if(!get_path_from_file_chooser(filepath, ".itins", GTK_FILE_CHOOSER_ACTION_OPEN, "")) return;
	ItinsLoadFileResults results = load_itineraries_from_bfile(filepath, false);
	if(results.itins.departures == NULL) return;
	free_all_porkchop_analyzer_itins();

	pa_departures = results.itins.departures;
	pa_system = results.system;
	pa_params.num_deps = results.header.num_deps;
	pa_params.num_itins = results.header.num_itins;
	pa_params.file_header_data = results.header;
	pa_params.calc_data = results.itins.calc_data;

	printf("Version: %d\t", results.header.file_version);
	printf("File type: %d\t", results.header.file_type);
	printf("Num deps: %d\t", results.header.num_deps);
	printf("Num nodes: %d\t", results.header.num_nodes);
	printf("Num itins: %d\t", results.header.num_itins);
	printf("Valid: %d\n", results.header.valid);
	printf("%s\t%s\n", results.system->name, results.system->cb->name);

	printf("Mindep: %f\t", results.itins.calc_data.min_dep_t);
	printf("Maxdep: %f\t", results.itins.calc_data.max_dep_t);
	printf("Maxarr: %f\t", results.itins.calc_data.max_arr_t);
	printf("Maxdur: %f\t", results.itins.calc_data.max_dur);
	printf("lam: %d\t", results.itins.calc_data.max_num_lambert_revolutions);
	printf("deps: %d\t", results.itins.calc_data.num_transfer_per_dep);
	printf("\n");

	pa_points.all = malloc(pa_params.num_itins * sizeof(PorkchopAnalyzerPoint *));
	int index = 0;
	struct ItinStep **arrivals = malloc(pa_params.num_itins * sizeof(struct ItinStep*));
	for(int i = 0; i < pa_params.num_deps; i++) store_itineraries_in_array(pa_departures[i], arrivals, &index);
	for(int i = 0; i < pa_params.num_itins; i++) {
		pa_points.all[i] = malloc(sizeof(PorkchopAnalyzerPoint));
		pa_points.all[i]->data = create_porkchop_point(arrivals[i], get_first(arrivals[i])->body->atmo_alt + pa_dep_periapsis, arrivals[i]->body->atmo_alt + pa_arr_periapsis);
		pa_points.all[i]->inside_filter = true;
		pa_points.all[i]->group = NULL;
	}
	free(arrivals);

	pa_points.fb_dv = malloc(pa_params.num_itins * sizeof(PorkchopAnalyzerPoint *));
	pa_points.capcirc_dv = malloc(pa_params.num_itins * sizeof(PorkchopAnalyzerPoint *));
	memcpy(pa_points.fb_dv, pa_points.all, pa_params.num_itins * sizeof(PorkchopAnalyzerPoint *));
	memcpy(pa_points.capcirc_dv, pa_points.all, pa_params.num_itins * sizeof(PorkchopAnalyzerPoint *));
	sort_porkchop(pa_points.fb_dv, pa_params.num_itins, PA_SORTING_PARAM_FLYBYDV);
	sort_porkchop(pa_points.capcirc_dv, pa_params.num_itins, PA_SORTING_PARAM_CAPDV);
	pa_points.curr = pa_porkchop_diagram->arr_type == TF_FLYBY ? pa_points.fb_dv : pa_points.capcirc_dv;

	initialize_itinerary_groups();
	update_camera_to_celestial_system(pa_itin_preview_camera, pa_system, deg2rad(90), 0);
	pa_body_show_status = (bool*) calloc(pa_system->num_bodies, sizeof(bool));

	update_best_itin();
	pa_update_preview();
	scatter_points_in_porkchop_diagram(pa_porkchop_diagram, pa_points.curr, pa_params.num_itins, pa_system, true);
	reset_min_max_feedback(1);



	//
	// free_all_porkchop_analyzer_itins();
	// struct ItinsLoadFileResults load_results = load_itineraries_from_bfile(filepath);
	// char param_string[1000];
	// print_header_data_to_string(load_results.header, param_string, get_settings_datetime_type());
	// printf("%s\n", param_string);
	// if(load_results.departures == NULL) return;
	//
	// if(pa_analysis_params.num_deps > 0 && pa_analysis_params.file_type > 2) {
	// 	if(pa_analysis_params.calc_data.seq_info.to_target.type == ITIN_SEQ_INFO_TO_TARGET) free(pa_analysis_params.calc_data.seq_info.to_target.flyby_bodies);
	// 	if(pa_analysis_params.calc_data.seq_info.spec_seq.type == ITIN_SEQ_INFO_SPEC_SEQ) free(pa_analysis_params.calc_data.seq_info.spec_seq.bodies);
	// }
	// pa_analysis_params = load_results.header;
	// pa_num_deps = load_results.header.num_deps;
	// pa_departures = load_results.departures;
	// pa_system = load_results.header.system;
	// update_camera_to_celestial_system(pa_itin_preview_camera, pa_system, deg2rad(90), 0);
	// if(body_show_status_pa != NULL) free(body_show_status_pa);
	// body_show_status_pa = (int*) calloc(pa_system->num_bodies, sizeof(int));
	// analyze_departure_itins();
	//
	// update_pa_porkchop_diagram();
	// pa_update_preview();
}

G_MODULE_EXPORT void on_save_best_itinerary(GtkWidget* widget, gpointer data) {
	struct ItinStep *first = get_first(pa_curr_transfer);
	if(first == NULL) return;

	char filepath[255];
	if(!get_path_from_file_chooser(filepath, ".itin", GTK_FILE_CHOOSER_ACTION_SAVE, "")) return;
	store_single_itinerary_in_bfile(first, pa_system, filepath);
}

G_MODULE_EXPORT void show_pa_analysis_parameters() {
	// if(pa_analysis_params.num_deps == 0) return;
	// char param_string[1000];
	// print_header_data_to_string(pa_analysis_params, param_string, get_settings_datetime_type());
	// show_msg_window(param_string);
}

G_MODULE_EXPORT void on_last_transfer_type_changed_pa(GtkWidget* widget, gpointer data) {
	if(!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget))) return;
	const char *name = gtk_widget_get_name(widget);
	if		(strcmp(name, "fb") == 0) pa_porkchop_diagram->arr_type = TF_FLYBY;
	else if	(strcmp(name, "capture") == 0) pa_porkchop_diagram->arr_type = TF_CAPTURE;
	else if	(strcmp(name, "circ") == 0) pa_porkchop_diagram->arr_type = TF_CIRC;

	if(pa_points.curr == NULL) return;
	pa_points.curr = pa_porkchop_diagram->arr_type == TF_FLYBY ? pa_points.fb_dv : pa_points.capcirc_dv;

	update_best_itin();
	pa_update_preview();
	scatter_points_in_porkchop_diagram(pa_porkchop_diagram, pa_points.curr, pa_params.num_itins, pa_system, false);
	reset_min_max_feedback(0);
}

void update_pa(bool reset_pc_bdrs) {
	scatter_points_in_porkchop_diagram(pa_porkchop_diagram, pa_points.curr, pa_params.num_itins, pa_system, reset_pc_bdrs);
	pa_update_preview();
	update_group_overview();
	reset_min_max_feedback(0);
}

// gboolean are_any_porkchop_points_in_filter(const double min[6], const double max[6]) {
// 	// show only groups inside filter in gui (setting visible below)
// 	for(int group_idx = 0; group_idx < pa_num_groups; group_idx++) pa_groups_depr[group_idx].has_itin_inside_filter = 0;
//
// 	int init_num_itins = 0;
//
// 	struct PorkchopPoint pp;
// 	for(int i = 0; i < pa_num_itins; i++) {
// 		if(pa_porkchop_points[i].inside_filter && pa_porkchop_points[i].group->show_group) init_num_itins++;
// 		pp = pa_porkchop_points[i].data;
//
// 		double dv_sat = pp.dv_dsm;
// 		if(pa_last_transfer_type == TF_CAPTURE)	dv_sat += pp.dv_arr_cap;
// 		if(pa_last_transfer_type == TF_CIRC)	dv_sat += pp.dv_arr_circ;
//
// 		if(	!(pp.dep_date 			< min[PA_DEP] || pp.dep_date 			> max[PA_DEP] ||
// 			  pp.dep_date+pp.dur 	< min[PA_ARR] || pp.dep_date+pp.dur 	> max[PA_ARR] ||
// 			  pp.dur 				< min[PA_DUR] || pp.dur 				> max[PA_DUR] ||
// 			  pp.dv_dep + dv_sat	< min[PA_TOTDV] || pp.dv_dep + dv_sat	> max[PA_TOTDV] ||
// 			  pp.dv_dep 			< min[PA_DEPDV] || pp.dv_dep 			> max[PA_DEPDV] ||
// 			  dv_sat 				< min[PA_SATDV] || dv_sat 				> max[PA_SATDV])) return TRUE;
// 	}
// 	return FALSE;
// }

void apply_filter() {
	if(pa_params.num_itins == 0) return;
	double min[6], max[6];

	DateSystem date_system = get_settings_datetime_system();

	char *string;
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_pa_min_feedback[PA_DEP]));
	min[PA_DEP] = epoch2seconds(convert_date_JD(date_from_string(string, date_system)), pa_system->ut0, date_system)-60;	// rounding imprecision in filter entry field
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_pa_max_feedback[PA_DEP]));
	max[PA_DEP] = epoch2seconds(convert_date_JD(date_from_string(string, date_system))+1, pa_system->ut0, date_system);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_pa_min_feedback[PA_ARR]));
	min[PA_ARR] = epoch2seconds(convert_date_JD(date_from_string(string, date_system)), pa_system->ut0, date_system)-60;	// rounding imprecision in filter entry field
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_pa_max_feedback[PA_ARR]));
	max[PA_ARR] = epoch2seconds(convert_date_JD(date_from_string(string, date_system))+1, pa_system->ut0, date_system);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_pa_min_feedback[PA_DUR]));
	min[PA_DUR] = strtod(string, NULL)*secs_per_day(date_system);
	string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_pa_max_feedback[PA_DUR]));
	max[PA_DUR] = strtod(string, NULL)*secs_per_day(date_system);

	for(int i = 2; i < 6; i++) {
		string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_pa_min_feedback[i]));
		min[i] = strtod(string, NULL)-0.01;	// rounding imprecision in filter entry field
		string = (char*) gtk_entry_get_text(GTK_ENTRY(tf_pa_max_feedback[i]));
		max[i] = strtod(string, NULL)+0.01;	// rounding imprecision in filter entry field
		if(i == 2) {min[i] *= secs_per_day(date_system); max[i] *= secs_per_day(date_system);}
	}

	for(int i = 0; i < 6; i++) {
		if(min[i] > max[i]) {
			double temp = min[i];
			min[i] = max[i];
			max[i] = temp;
		}
	}

	for(int group_idx = 0; group_idx < pa_num_groups; group_idx++) pa_groups[group_idx].has_itin_inside_filter = false;
	for(int i = 0; i < pa_params.num_itins; i++) {
		struct PorkchopPoint pp = pa_points.curr[i]->data;

		double dv_sat = pp.dv_dsm;
		if(pa_porkchop_diagram->arr_type == TF_CAPTURE)	dv_sat += pp.dv_arr_cap;
		if(pa_porkchop_diagram->arr_type == TF_CIRC)	dv_sat += pp.dv_arr_circ;

		if(	pp.dep_date 		< min[PA_DEP] 	|| pp.dep_date 			> max[PA_DEP] ||
			pp.dep_date+pp.dur 	< min[PA_ARR] 	|| pp.dep_date+pp.dur 	> max[PA_ARR] ||
			pp.dur 				< min[PA_DUR] 	|| pp.dur 				> max[PA_DUR] ||
			pp.dv_dep + dv_sat	< min[PA_TOTDV] || pp.dv_dep + dv_sat	> max[PA_TOTDV] ||
			pp.dv_dep 			< min[PA_DEPDV] || pp.dv_dep 			> max[PA_DEPDV] ||
			dv_sat 				< min[PA_SATDV] || dv_sat 				> max[PA_SATDV]) pa_points.curr[i]->inside_filter = false;
		else {
			pa_points.curr[i]->inside_filter = true;
			pa_points.curr[i]->group->has_itin_inside_filter = true;
		}
	}

	// if(!are_any_porkchop_points_in_filter(min, max)) return;

	// show only groups inside filter in gui (setting visible below)
	// for(int group_idx = 0; group_idx < pa_num_groups; group_idx++) pa_groups[group_idx].has_itin_inside_filter = 0;

	// int init_num_itins = 0, rem_num_itins = 0;
	//
	// struct PorkchopPoint pp;
	// for(int i = 0; i < pa_num_itins; i++) {
	// 	if(pa_porkchop_points[i].inside_filter && pa_porkchop_points[i].group->show_group) init_num_itins++;
	//
	// 	pa_porkchop_points[i].inside_filter = 1;
	// 	pp = pa_porkchop_points[i].data;
	//
	// 	double dv_sat = pp.dv_dsm;
	// 	if(pa_last_transfer_type == TF_CAPTURE)	dv_sat += pp.dv_arr_cap;
	// 	if(pa_last_transfer_type == TF_CIRC)	dv_sat += pp.dv_arr_circ;
	//
	// 	if(	pp.dep_date 		< min[PA_DEP] 	|| pp.dep_date 			> max[PA_DEP] ||
	// 		pp.dep_date+pp.dur 	< min[PA_ARR] 	|| pp.dep_date+pp.dur 	> max[PA_ARR] ||
	// 		pp.dur 				< min[PA_DUR] 	|| pp.dur 				> max[PA_DUR] ||
	// 		pp.dv_dep + dv_sat	< min[PA_TOTDV] || pp.dv_dep + dv_sat	> max[PA_TOTDV] ||
	// 		pp.dv_dep 			< min[PA_DEPDV] || pp.dv_dep 			> max[PA_DEPDV] ||
	// 		dv_sat 				< min[PA_SATDV] || dv_sat 				> max[PA_SATDV]) pa_porkchop_points[i].inside_filter = 0;
	// 	else pa_porkchop_points[i].group->has_itin_inside_filter = 1;
	//
	// 	if(pa_porkchop_points[i].inside_filter && pa_porkchop_points[i].group->show_group) rem_num_itins++;
	// }
}

G_MODULE_EXPORT void on_apply_filter(GtkWidget* widget, gpointer data) {
	if(pa_params.num_itins == 0) return;
	apply_filter();
	// reset_min_max_feedback(0);
	// apply_filter();
	if(!pa_curr_point->inside_filter) update_best_itin();
	update_pa(true);
}

G_MODULE_EXPORT void on_pa_update(GtkWidget* widget, gpointer data) {
	if(pa_params.num_itins == 0) return;
	reset_min_max_feedback(0);
	apply_filter();
	// update_best_itin();
	update_pa(false);
}

G_MODULE_EXPORT void on_reset_porkchop(GtkWidget* widget, gpointer data) {
	if(pa_params.num_itins == 0) return;
	for(int i = 0; i < pa_params.num_itins; i++) pa_points.curr[i]->inside_filter = 1;
	for(int i = 0; i < pa_num_groups; i++) {pa_groups[i].show = 1; pa_groups[i].has_itin_inside_filter = 1;}
	update_best_itin();
	update_pa(true);
}

G_MODULE_EXPORT void on_prev_transfer_pa(GtkWidget* widget, gpointer data) {
	if(pa_curr_transfer == NULL) return;
	if(pa_curr_transfer->prev != NULL) pa_curr_transfer = pa_curr_transfer->prev;
	pa_curr_t = pa_curr_transfer->t;
	pa_update_preview();
}

G_MODULE_EXPORT void on_next_transfer_pa(GtkWidget* widget, gpointer data) {
	if(pa_curr_transfer == NULL) return;
	if(pa_curr_transfer->next != NULL) pa_curr_transfer = pa_curr_transfer->next[0];
	pa_curr_t = pa_curr_transfer->t;
	pa_update_preview();
}

G_MODULE_EXPORT void on_switch_steps_groups(GtkWidget* widget, gpointer data) {
	if(strcmp(gtk_stack_get_visible_child_name(GTK_STACK(st_pa_step_group_selector)), "page0") == 0)
		gtk_stack_set_visible_child_name(GTK_STACK(st_pa_step_group_selector), "page1");
	else
		gtk_stack_set_visible_child_name(GTK_STACK(st_pa_step_group_selector), "page0");
}

void end_porkchop_analyzer() {
	free_all_porkchop_analyzer_itins();
	destroy_camera(pa_itin_preview_camera);
	// destroy_screen(pa_porkchop_screen);
	destroy_porkchop_diagram(pa_porkchop_diagram);
}