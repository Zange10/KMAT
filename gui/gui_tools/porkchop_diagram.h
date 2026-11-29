#ifndef KMAT_PORKCHOP_DIAGRAM_H
#define KMAT_PORKCHOP_DIAGRAM_H

#include "coordinate_system.h"
#include "gui/transfer_app/porkchop_analyzer_tools.h"

typedef struct PorkchopDiagram {
	CoordinateSystem *coord_sys;
	PorkchopAnalyzerPoint **points;
	struct ItinStep **curr_itin;
	int num_points;
	CelestSystem *system;
	void (*update_selected_itin)(PorkchopAnalyzerPoint *point);
	enum PorkchopYAxisType {PC_YAXIS_DUR, PC_YAXIS_ARRDATE} y_axis_type;
	enum LastTransferType arr_type;
	double min_dep, max_dep, min_arr, max_arr, min_dur, max_dur;
} PorkchopDiagram;

PorkchopDiagram * new_porkchop_diagram(GtkWidget *drawing_area, void (*update_selected_itin)(PorkchopAnalyzerPoint *point), struct ItinStep **curr_itin);
void scatter_points_in_porkchop_diagram(PorkchopDiagram *pcd, PorkchopAnalyzerPoint **points, int num_itins, CelestSystem *system, bool reset_bdrs);
void set_porkchop_points_outside_screen_to_outside_filter(PorkchopDiagram *pcd);
void destroy_porkchop_diagram(PorkchopDiagram *pcd);

#endif //KMAT_PORKCHOP_DIAGRAM_H
