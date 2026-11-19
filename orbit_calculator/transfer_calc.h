#ifndef KSP_TRANSFER_CALC_H
#define KSP_TRANSFER_CALC_H

#include "itin_tool.h"
#include "tools/celestial_systems.h"



typedef struct Itin_Calc_Data_depr {
	double min_dep;
	double jd_max_dep;
	double jd_max_arr;
	double max_duration;
	double step_dep_date;
	int num_deps_per_date;
	int max_num_waiting_orbits;
	struct Dv_Filter dv_filter;
	struct Calc_Acc calc_acc;
	ItinSequenceInfo seq_info;
} Itin_Calc_Data_depr;

typedef struct Itin_Calc_Data {
	double min_dep_t;
	double max_dep_t;
	double max_arr_t;
	double max_dur;
	double dep_date_step;
	int num_transfer_per_dep;
	int max_num_lambert_revolutions;
	struct Dv_Filter dv_filter;
	Calc_Acc calc_acc;
	ItinSequenceInfo seq_info;
} Itin_Calc_Data;

typedef struct Itin_Calc_Results {
	struct ItinStep **departures;
	int num_deps, num_nodes, num_itins;
} Itin_Calc_Results;

typedef struct Transfer_Calc_Status_depr {
	int num_itins;
	int num_deps;
	double jd_diff;
	double progress;
} Transfer_Calc_Status_depr;

typedef struct Transfer_Calc_Status {
	int num_itins;
	int num_deps;
	int total_num_deps;
	double progress;
} Transfer_Calc_Status;

Itin_Calc_Results search_for_itineraries(Itin_Calc_Data calc_data);

Transfer_Calc_Status get_current_transfer_calc_status();

#endif //KSP_TRANSFER_CALC_H
