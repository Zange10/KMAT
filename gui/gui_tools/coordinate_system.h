#ifndef KMAT_COORDINATE_SYSTEM_H
#define KMAT_COORDINATE_SYSTEM_H

#include "screen.h"

typedef struct CoordinateSystem CoordinateSystem;
typedef struct CSDataPointGroup CSDataPointGroup;
typedef struct CSDataPoint CSDataPoint;
typedef enum CSAxisLabelType CSAxisLabelType;
typedef enum CSDataPlotType CSDataPlotType;

#include "gui/itin_rework/mesh.h"
#include "gui/itin_rework/quad.h"
#include "gui/itin_rework/boundary.h"

enum CSAxisLabelType {
	CS_AXIS_NUMBER,
	CS_AXIS_DATE
};

enum CSDataPlotType {
	CS_PLOT_TYPE_PLOT,
	CS_PLOT_TYPE_SCATTER,
	CS_PLOT_TYPE_PLOT_SCATTER,
	CS_PLOT_TYPE_BDR_PLOT,
	CS_PLOT_TYPE_BDR_SCATTER,
	CS_PLOT_TYPE_BDR_PLOT_SCATTER,
	CS_PLOT_TYPE_MESH_INTERPOLATION,
	CS_PLOT_TYPE_MESH_SKELETON,
	CS_PLOT_TYPE_MESH_TRIANGLE_DEBUG,
	CS_PLOT_TYPE_MESH_BOXES,
	CS_PLOT_TYPE_QUAD_INTERPOLATION,
	CS_PLOT_TYPE_QUAD_SKELETON,
	CS_PLOT_TYPE_QUAD_DEBUG
};

struct CSDataPoint {
	double x,y;
	PixelColor color;
};

struct CSDataPointGroup {
	size_t num_points;
	CSDataPoint *points;
	Mesh2 *mesh;
	Quad *root_quad;
	Boundary *bdr;
	int mesh_val_idx;
	int quad_val_idx;
	bool free_mesh_on_clear;
	bool free_quad_on_clear;
	CSDataPlotType plot_type;
};

struct CoordinateSystem {
	Screen *screen;
	Vector3 min, max;
	Vector2 origin;
	Vector2 mouse_hover_pos;
	bool show_hover_position;
	CSDataPointGroup **groups;
	size_t num_point_groups, point_group_cap;
	CSAxisLabelType x_axis_type, y_axis_type, z_axis_type;
};

CoordinateSystem * new_coordinate_system(GtkWidget *drawing_area);

void clear_coordinate_system(CoordinateSystem *coord_sys);
void update_coordinate_system_hover_position(GtkWidget *widget, GdkEventButton *event, CoordinateSystem *coord_sys);
void plot_data2(CoordinateSystem *coord_sys, DataArray2 *data, CSAxisLabelType x_axis_type, CSAxisLabelType y_axis_type, bool clear_prev_data);
void scatter_data2(CoordinateSystem *coord_sys, DataArray2 *data, CSAxisLabelType x_axis_type, CSAxisLabelType y_axis_type, bool clear_prev_data);
void plot_scatter_data2(CoordinateSystem *coord_sys, DataArray2 *data, CSAxisLabelType x_axis_type, CSAxisLabelType y_axis_type, bool clear_prev_data);
void scatter_data3(CoordinateSystem *coord_sys, DataArray3 *data, CSAxisLabelType x_axis_type, CSAxisLabelType y_axis_type, CSAxisLabelType z_axis_type, bool clear_prev_data);
void plot_boundary(CoordinateSystem *coord_sys, Boundary *bdr, CSAxisLabelType x_axis_type, CSAxisLabelType y_axis_type, bool free_bdr_on_clear, bool clear_prev_data);
void scatter_boundary(CoordinateSystem *coord_sys, Boundary *bdr, CSAxisLabelType x_axis_type, CSAxisLabelType y_axis_type, bool free_bdr_on_clear, bool clear_prev_data);
void plot_scatter_boundary(CoordinateSystem *coord_sys, Boundary *bdr, CSAxisLabelType x_axis_type, CSAxisLabelType y_axis_type, bool free_bdr_on_clear, bool clear_prev_data);
void attach_mesh_to_coordinate_system(CoordinateSystem *coord_sys, Mesh2 *mesh, CSDataPlotType plot_type, CSAxisLabelType x_axis_type, CSAxisLabelType y_axis_type, CSAxisLabelType z_axis_type, bool free_mesh_on_clear, int mesh_val_idx, bool free_prev_data);
void attach_quad_to_coordinate_system(CoordinateSystem *coord_sys, Quad *root_quad, CSDataPlotType plot_type, CSAxisLabelType x_axis_type, CSAxisLabelType y_axis_type, CSAxisLabelType z_axis_type, bool free_mesh_on_clear, int quad_val_idx, bool free_prev_data);
size_t get_coordinate_system_total_number_of_points(CoordinateSystem *coord_sys);
Vector2 to_coordinate_system_space(Vector2 val, CoordinateSystem *coord_sys);
Vector2 from_coordinate_system_space(Vector2 pos, CoordinateSystem *coord_sys);
void destroy_coordinate_system(CoordinateSystem *coord_sys);

#endif //KMAT_COORDINATE_SYSTEM_H