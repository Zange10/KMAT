#ifndef KMAT_PORKCHOP_DIAGRAM_H
#define KMAT_PORKCHOP_DIAGRAM_H

#include "coordinate_system.h"
#include "gui/transfer_app/porkchop_analyzer_tools.h"

typedef struct PorkchopDiagram {
	CoordinateSystem *coord_sys;
	PorkchopAnalyzerPoint **points;
	struct ItinStep **curr_itin;
	int num_points;
	int pa_yaxis_type;
	enum LastTransferType pa_last_transfer_type;
	CelestSystem *system;
	void (*update_selected_itin)(PorkchopAnalyzerPoint *point);
} PorkchopDiagram;

PorkchopDiagram * new_porkchop_diagram(GtkWidget *drawing_area, void (*update_selected_itin)(PorkchopAnalyzerPoint *point), struct ItinStep **curr_itin);
void scatter_points_in_porkchop_diagram(PorkchopDiagram *pcd, PorkchopAnalyzerPoint **points, int num_itins, CelestSystem *system, enum LastTransferType pa_last_transfer_type, int pa_yaxis_type);
void destroy_porkchop_diagram(PorkchopDiagram *pcd);

#endif //KMAT_PORKCHOP_DIAGRAM_H
