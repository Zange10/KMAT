#include "porkchop_diagram.h"

#include <math.h>

#include "coordinate_system_drawing.h"
#include "gui/settings.h"

void on_porkchop_mouse_move(GtkWidget *widget, GdkEventMotion *event, PorkchopDiagram *pcd);
gboolean on_porkchop_mouse_click(GtkWidget *widget, GdkEventButton *event, PorkchopDiagram *pcd);

PorkchopDiagram * new_porkchop_diagram(GtkWidget *drawing_area, void (*update_selected_itin)(PorkchopAnalyzerPoint *point), struct ItinStep **curr_itin) {
	PorkchopDiagram *new_porkchop_diagram = malloc(sizeof(PorkchopDiagram));
	new_porkchop_diagram->coord_sys = new_coordinate_system(drawing_area);
	new_porkchop_diagram->points = NULL;
	new_porkchop_diagram->update_selected_itin = update_selected_itin;
	new_porkchop_diagram->curr_itin = curr_itin;

	g_signal_connect(drawing_area, "motion-notify-event", G_CALLBACK(on_porkchop_mouse_move), new_porkchop_diagram);
	g_signal_connect(drawing_area, "scroll-event", G_CALLBACK(on_porkchop_mouse_move), new_porkchop_diagram);
	g_signal_connect(drawing_area, "button-press-event", G_CALLBACK(on_porkchop_mouse_click), new_porkchop_diagram);
	g_signal_connect(drawing_area, "leave-notify-event", G_CALLBACK(on_porkchop_mouse_move), new_porkchop_diagram);

	return new_porkchop_diagram;
}

void on_porkchop_mouse_move(GtkWidget *widget, GdkEventMotion *event, PorkchopDiagram *pcd) {
	if(!pcd->points) return;
	Vector2 mouse_pos = {
		event->x,
		event->y
	};

	double radius = 5;
	double sq_radius = radius*radius;
	cairo_t *cr = pcd->coord_sys->screen->dynamic_layer.cr;
	cairo_set_source_rgba(cr, 0, 0, 1.0, 1.0);

	bool best_drawn = false;

	for(int i = 0; i < pcd->num_points; i++) {
		if(!pcd->points[i]->inside_filter || !pcd->points[i]->group->show) continue;

		double jd_dep = seconds2epoch(pcd->points[i]->data.dep_date, pcd->system->ut0, get_settings_datetime_system());
		double dur = pcd->points[i]->data.dur / secs_per_day(get_settings_datetime_system());
		double jd_arr = jd_dep + dur;

		Vector2 p = to_coordinate_system_space(vec2(jd_dep, pcd->pa_yaxis_type == 0 ? dur : jd_arr), pcd->coord_sys);
		Vector2 origin = pcd->coord_sys->origin;
		if(p.x < origin.x || p.y > origin.y || p.x > pcd->coord_sys->screen->width || p.y < 0) continue;


		if(!best_drawn) {
			cairo_set_source_rgba(cr, 1.0, 0, 0, 1.0);
			draw_point_into_coordinate_system(cr, p, origin, pcd->coord_sys->screen->width, 6);
			cairo_set_source_rgba(cr, 0.3, 0, 1, 1.0);
			best_drawn = true;
		}

		bool inside_radius = sq_mag_vec2(subtract_vec2(p, mouse_pos)) < sq_radius;
		if(!inside_radius) continue;
		draw_point_into_coordinate_system(cr, p, origin, pcd->coord_sys->screen->width, 5);

		// right mouse button clicked
		// if(event->state & GDK_BUTTON3_MASK) {
		// 	pcd->update_selected_itin(pcd->points[i]);
		// }
		break;
	}

	if(*pcd->curr_itin) {
		cairo_set_source_rgba(cr, 0.0, 0.0, 1.0, 1.0);
		double jd_dep = seconds2epoch(get_first(*pcd->curr_itin)->t, pcd->system->ut0, get_settings_datetime_system());
		double dur = (get_last(*pcd->curr_itin)->t - get_first(*pcd->curr_itin)->t) / secs_per_day(get_settings_datetime_system());
		double jd_arr = jd_dep + dur;
		Vector2 p = to_coordinate_system_space(vec2(jd_dep, pcd->pa_yaxis_type == 0 ? dur : jd_arr), pcd->coord_sys);
		draw_point_into_coordinate_system(cr, p, pcd->coord_sys->origin, pcd->coord_sys->screen->width, 4);
	}
	// cairo_set_source_rgba(cr, 1.0, 0, 1.0, 0.5);
	// cairo_arc(cr, mouse_pos.x, mouse_pos.y, radius, 0, 2 * M_PI);
	// cairo_fill(cr);
}

gboolean on_porkchop_mouse_click(GtkWidget *widget, GdkEventButton *event, PorkchopDiagram *pcd) {
	if(!pcd->points) return FALSE;
	Vector2 mouse_pos = {
		event->x,
		event->y
	};

	double radius = 5;
	double sq_radius = radius*radius;
	cairo_t *cr = pcd->coord_sys->screen->dynamic_layer.cr;
	cairo_set_source_rgba(cr, 0.3, 0, 1, 1.0);

	// bool best_drawn = false;

	for(int i = 0; i < pcd->num_points; i++) {
		if(!pcd->points[i]->inside_filter || !pcd->points[i]->group->show) continue;

		double jd_dep = seconds2epoch(pcd->points[i]->data.dep_date, pcd->system->ut0, get_settings_datetime_system());
		double dur = pcd->points[i]->data.dur / secs_per_day(get_settings_datetime_system());
		double jd_arr = jd_dep + dur;

		Vector2 p = to_coordinate_system_space(vec2(jd_dep, pcd->pa_yaxis_type == 0 ? dur : jd_arr), pcd->coord_sys);
		Vector2 origin = pcd->coord_sys->origin;
		if(p.x < origin.x || p.y > origin.y || p.x > pcd->coord_sys->screen->width || p.y < 0) continue;

		bool inside_radius = sq_mag_vec2(subtract_vec2(p, mouse_pos)) < sq_radius;
		if(!inside_radius) continue;
		draw_point_into_coordinate_system(cr, p, origin, pcd->coord_sys->screen->width, 5);

		// right mouse button clicked
		if(event->button == 3) {
			pcd->update_selected_itin(pcd->points[i]);
		}
		break;
	}

	if(*pcd->curr_itin) {
		cairo_set_source_rgba(cr, 0.0, 0.0, 1.0, 1.0);
		double jd_dep = seconds2epoch(get_first(*pcd->curr_itin)->t, pcd->system->ut0, get_settings_datetime_system());
		double dur = (get_last(*pcd->curr_itin)->t - get_first(*pcd->curr_itin)->t) / secs_per_day(get_settings_datetime_system());
		double jd_arr = jd_dep + dur;
		Vector2 p = to_coordinate_system_space(vec2(jd_dep, pcd->pa_yaxis_type == 0 ? dur : jd_arr), pcd->coord_sys);
		draw_point_into_coordinate_system(cr, p, pcd->coord_sys->origin, pcd->coord_sys->screen->width, 4);
	}

	// cairo_set_source_rgba(cr, 1.0, 0, 1.0, 0.5);
	// cairo_arc(cr, mouse_pos.x, mouse_pos.y, radius, 0, 2 * M_PI);
	// cairo_fill(cr);

	return FALSE;
}

void scatter_points_in_porkchop_diagram(PorkchopDiagram *pcd, PorkchopAnalyzerPoint **points, int num_itins, CelestSystem *system, enum LastTransferType pa_last_transfer_type, int pa_yaxis_type) {
	clear_coordinate_system(pcd->coord_sys);
	DataArray3 *data = data_array3_create();
	pcd->points = points;
	pcd->num_points = num_itins;
	pcd->pa_yaxis_type = pa_yaxis_type;
	pcd->system = system;
	pcd->pa_last_transfer_type = pa_last_transfer_type;

	for(int i = num_itins-1; i >= 0; i--) {
		if(!points[i]->inside_filter || !points[i]->group->show) continue;
		double jd_dep = seconds2epoch(points[i]->data.dep_date, system->ut0, get_settings_datetime_system());
		double dur = points[i]->data.dur / secs_per_day(get_settings_datetime_system());
		double jd_arr = jd_dep + dur;

		double val = points[i]->data.dv_dep + points[i]->data.dv_dsm;
		if(pa_last_transfer_type == TF_CAPTURE) val += points[i]->data.dv_arr_cap;
		else if(pa_last_transfer_type == TF_CIRC) val += points[i]->data.dv_arr_circ;

		if(pa_yaxis_type == 0)
			data_array3_append_new(data, vec3(jd_dep, dur, val));
		else
			data_array3_append_new(data, vec3(jd_dep, jd_arr, val));
	}

	scatter_data3(pcd->coord_sys, data, CS_AXIS_DATE, pa_yaxis_type == 0 ? CS_AXIS_NUMBER : CS_AXIS_DATE, CS_AXIS_NUMBER, true);
	GdkEventMotion event = {0};
	event.x = -100;
	event.y = -100;
	event.state = 0;
	on_porkchop_mouse_move(pcd->coord_sys->screen->drawing_area, &event, pcd);
}

void destroy_porkchop_diagram(PorkchopDiagram *pcd) {
	destroy_coordinate_system(pcd->coord_sys);
	free(pcd);
}
