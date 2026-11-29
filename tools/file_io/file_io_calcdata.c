#include "file_io_calcdata.h"

#include "file_io_celestial_system.h"
#include "file_io_header.h"
#include "file_io_readwrite.h"
#include "orbit_calculator/transfer_calc.h"


struct CalcDataBinV1 {
	double jd_min_dep;
	double jd_max_dep;
	double jd_max_arr;
	double max_duration;
	double step_dep_date;
	int num_deps_per_date;
	int max_num_waiting_orbits;
	struct Dv_Filter dv_filter;
};

struct CalcDataBinV2 {
	double jd_min_dep;
	double jd_max_dep;
	double jd_max_arr;
	double max_duration;
	double step_dep_date;
	int num_deps_per_date;
	int max_num_waiting_orbits;
	struct Dv_Filter dv_filter;
	struct Calc_Acc calc_acc;
};

void store_dvfilter_in_bfile(FILE *file, struct Dv_Filter dv_filter) {
	write_dbl(file, dv_filter.max_totdv);
	write_dbl(file, dv_filter.max_depdv);
	write_dbl(file, dv_filter.max_satdv);
	write_dbl(file, dv_filter.dep_periapsis);
	write_dbl(file, dv_filter.arr_periapsis);
	write_u8(file, dv_filter.last_transfer_type);
}

void store_calcacc_in_bfile(FILE *file, Calc_Acc calc_acc) {
	write_dbl(file, calc_acc.lambert);
	write_dbl(file, calc_acc.fb_finder);
}

void store_seqinfo_in_bfile(FILE *file, ItinSequenceInfo seq_info) {
	if(seq_info.to_target.type == ITIN_SEQ_INFO_TO_TARGET) {
		CelestSystem *system = seq_info.to_target.system;
		write_u8(file, seq_info.to_target.type);
		write_u32(file, seq_info.to_target.num_flyby_bodies);
		write_i32(file, get_body_system_id(seq_info.to_target.dep_body, system));
		write_i32(file, get_body_system_id(seq_info.to_target.arr_body, system));
		for(int i = 0; i < seq_info.to_target.num_flyby_bodies; i++)
			write_i32(file, get_body_system_id(seq_info.to_target.flyby_bodies[i], system));

	} else {
		CelestSystem *system = seq_info.spec_seq.system;
		write_u8(file, seq_info.spec_seq.type);
		write_u32(file, seq_info.spec_seq.num_steps);
		for(int i = 0; i < seq_info.spec_seq.num_steps; i++)
			write_i32(file, get_body_system_id(seq_info.spec_seq.bodies[i], system));
	}
}

bool store_calcdata_in_bfile(FILE *file, Itin_Calc_Data calc_data, int calcdata_version) {
	if(calcdata_version == 3) {
		write_dbl(file, calc_data.min_dep_t);
		write_dbl(file, calc_data.max_dep_t);
		write_dbl(file, calc_data.max_arr_t);
		write_dbl(file, calc_data.max_dur);
		write_dbl(file, calc_data.dep_date_step);
		write_u32(file, calc_data.num_transfer_per_dep);
		write_u32(file, calc_data.max_num_lambert_revolutions);
		store_dvfilter_in_bfile(file, calc_data.dv_filter);
		store_calcacc_in_bfile(file, calc_data.calc_acc);
		store_seqinfo_in_bfile(file, calc_data.seq_info);
		write_i32(file, -1);
	} else {
		return false;
	}
	return true;
}


void load_dvfilter_from_bfile(FILE *file, struct Dv_Filter *dv_filter) {
	read_dbl(file, &dv_filter->max_totdv);
	read_dbl(file, &dv_filter->max_depdv);
	read_dbl(file, &dv_filter->max_satdv);
	read_dbl(file, &dv_filter->dep_periapsis);
	read_dbl(file, &dv_filter->arr_periapsis);
	read_u8(file, &dv_filter->last_transfer_type);
}

void load_calcacc_from_bfile(FILE *file, Calc_Acc *calc_acc) {
	read_dbl(file, &calc_acc->lambert);
	read_dbl(file, &calc_acc->fb_finder);
}


void load_seqinfo_from_bfile(FILE *file, ItinSequenceInfo *seq_info, CelestSystem *system) {
	int body_id;
	int type;
	read_u8(file, &type);
	if(type == ITIN_SEQ_INFO_TO_TARGET) {
		seq_info->to_target.system = system;
		seq_info->to_target.type = type;
		read_u32(file, &seq_info->to_target.num_flyby_bodies);
		read_u32(file, &body_id); seq_info->to_target.dep_body = system->bodies[body_id];
		read_u32(file, &body_id); seq_info->to_target.arr_body = system->bodies[body_id];
		seq_info->to_target.flyby_bodies = malloc(seq_info->to_target.num_flyby_bodies * sizeof(Body*));
		for(int i = 0; i < seq_info->to_target.num_flyby_bodies; i++) {
			read_u32(file, &body_id); seq_info->to_target.flyby_bodies[i] = system->bodies[body_id];
		}

	} else {
		seq_info->spec_seq.system = system;
		seq_info->spec_seq.type = type;
		read_u32(file, &seq_info->spec_seq.num_steps);
		seq_info->spec_seq.bodies = malloc(seq_info->spec_seq.num_steps * sizeof(Body*));
		for(int i = 0; i < seq_info->spec_seq.num_steps; i++) {
			read_u32(file, &body_id); seq_info->spec_seq.bodies[i] = system->bodies[body_id];
		}
	}
}

Itin_Calc_Data load_calcdata_from_bfile(FILE *file, int calcdata_version, CelestSystem *system) {
	Itin_Calc_Data calc_data;

	if(calcdata_version == 1) {
		struct CalcDataBinV1 calc_data_bin;
		fread(&calc_data_bin, sizeof(struct CalcDataBinV1), 1, file);
		calc_data.min_dep_t = calc_data_bin.jd_min_dep*86400;	// needs to be corrected later after system has been initialized
		calc_data.max_dep_t = calc_data_bin.jd_max_dep*86400;	// needs to be corrected later after system has been initialized
		calc_data.max_arr_t = calc_data_bin.jd_max_arr*86400;	// needs to be corrected later after system has been initialized
		calc_data.max_dur = calc_data_bin.max_duration*86400;
		calc_data.max_num_lambert_revolutions = calc_data_bin.max_num_waiting_orbits;
		calc_data.dep_date_step = calc_data_bin.step_dep_date*86400;
		calc_data.num_transfer_per_dep = calc_data_bin.num_deps_per_date;
		calc_data.dv_filter = calc_data_bin.dv_filter;
		calc_data.calc_acc = (Calc_Acc) {1, 1};

	} else if(calcdata_version == 2) {
		struct CalcDataBinV2 calc_data_bin;
		fread(&calc_data_bin, sizeof(struct CalcDataBinV2), 1, file);
		calc_data.min_dep_t = calc_data_bin.jd_min_dep*86400;	// needs to be corrected later after system has been initialized
		calc_data.max_dep_t = calc_data_bin.jd_max_dep*86400;	// needs to be corrected later after system has been initialized
		calc_data.max_arr_t = calc_data_bin.jd_max_arr*86400;	// needs to be corrected later after system has been initialized
		calc_data.max_dur = calc_data_bin.max_duration*86400;
		calc_data.max_num_lambert_revolutions = calc_data_bin.max_num_waiting_orbits;
		calc_data.dep_date_step = calc_data_bin.step_dep_date*86400;
		calc_data.num_transfer_per_dep = calc_data_bin.num_deps_per_date;
		calc_data.dv_filter = calc_data_bin.dv_filter;
		calc_data.calc_acc = calc_data_bin.calc_acc;

	} else if(calcdata_version == 3) {
		read_dbl(file, &calc_data.min_dep_t);
		read_dbl(file, &calc_data.max_dep_t);
		read_dbl(file, &calc_data.max_arr_t);
		read_dbl(file, &calc_data.max_dur);
		read_dbl(file, &calc_data.dep_date_step);
		read_u32(file, &calc_data.num_transfer_per_dep);
		read_u32(file, &calc_data.max_num_lambert_revolutions);
		load_dvfilter_from_bfile(file, &calc_data.dv_filter);
		load_calcacc_from_bfile(file, &calc_data.calc_acc);
		load_seqinfo_from_bfile(file, &calc_data.seq_info, system);
		int end_designator; read_i32(file, &end_designator);
	}

	return calc_data;
}

bool store_single_itin_seq_in_bfile(FILE *file, CelestSystem *system, struct ItinStep *step) {
	while(step) {
		write_i32(file, get_body_system_id(step->body, system));
		if(step->next && step->next[0]) step = step->next[0];
		else step = NULL;
	}
	write_i32(file, -1);
}

int * load_single_itin_seq_from_bfile(FILE *file, int num_nodes, int file_version) {
	int *bodies_id = (int*) malloc(num_nodes * sizeof(int));

	if(file_version < 6) {
		fread(bodies_id, sizeof(int), num_nodes, file);
	} else {
		for(int i = 0; i < num_nodes; i++) {
			read_i32(file, &bodies_id[i]);
		}
	}

	int end_of_system_designator;
	read_i32(file, &end_of_system_designator);
	if(end_of_system_designator != -1) {
		free(bodies_id);
		return NULL;
	}

	return bodies_id;
}



// --------------


ItinSequenceInfo load_seqinfo_from_old_bfile(FILE *file, CelestSystem *system) {
	ItinSequenceInfo seq_info;

	int calc_type;
	fread(&calc_type, sizeof(int), 1, file);
	seq_info.to_target.type = calc_type;

	if(calc_type == ITIN_SEQ_INFO_TO_TARGET) {
		int num_flyby_bodies;
		fread(&num_flyby_bodies, sizeof(int), 1, file);
		seq_info.to_target.num_flyby_bodies = num_flyby_bodies;
		int *body_ids = malloc((num_flyby_bodies + 2) * sizeof(int));
		fread(body_ids, sizeof(int), num_flyby_bodies + 2, file);
		seq_info.to_target.flyby_bodies = malloc((num_flyby_bodies) * sizeof(Body *));
		seq_info.to_target.dep_body = system->bodies[body_ids[0]];
		seq_info.to_target.arr_body = system->bodies[body_ids[1]];
		for(int i = 0; i < num_flyby_bodies; i++)
			seq_info.to_target.flyby_bodies[i] = system->bodies[body_ids[i + 2]];
		free(body_ids);
		seq_info.to_target.system = system;
	} else if(calc_type == ITIN_SEQ_INFO_SPEC_SEQ) {
		int num_steps;
		fread(&num_steps, sizeof(int), 1, file);
		seq_info.spec_seq.num_steps = num_steps;
		int *body_ids = malloc(num_steps * sizeof(int));
		fread(body_ids, sizeof(int), num_steps, file);
		seq_info.spec_seq.bodies = malloc((num_steps) * sizeof(Body *));
		for(int i = 0; i < num_steps; i++)
			seq_info.spec_seq.bodies[i] = system->bodies[body_ids[i]];
		free(body_ids);
		seq_info.spec_seq.system = system;
	}

	int buf;
	fread(&buf, sizeof(int), 1, file);
	if(buf != -1) {
		printf("Problems reading itinerary file (Body list or header wrong)\n");
	}
	return seq_info;

	// switch(calcdata_version) {
	// 	case 3:
	// 		int calc_type3;
	// 		fread(&calc_type3, sizeof(int), 1, file);
	// 		seq_info.to_target.type = calc_type3;
	//
	// 		if(calc_type3 == ITIN_SEQ_INFO_TO_TARGET) {
	// 			int num_flyby_bodies;
	// 			fread(&num_flyby_bodies, sizeof(int), 1, file);
	// 			seq_info.to_target.num_flyby_bodies = num_flyby_bodies;
	// 			int *body_ids = malloc((num_flyby_bodies + 2) * sizeof(int));
	// 			fread(body_ids, sizeof(int), num_flyby_bodies + 2, file);
	// 			seq_info.to_target.flyby_bodies = malloc(
	// 				(num_flyby_bodies) * sizeof(Body *));
	// 			seq_info.to_target.dep_body = system->bodies[body_ids[0]];
	// 			seq_info.to_target.arr_body = system->bodies[body_ids[1]];
	// 			for(int i = 0; i < num_flyby_bodies; i++)
	// 				seq_info.to_target.flyby_bodies[i] = system->bodies[body_ids[i + 2]];
	// 			free(body_ids);
	// 			seq_info.to_target.system = system;
	// 		} else if(calc_type3 == ITIN_SEQ_INFO_SPEC_SEQ) {
	// 			int num_steps;
	// 			fread(&num_steps, sizeof(int), 1, file);
	// 			seq_info.spec_seq.num_steps = num_steps;
	// 			int *body_ids = malloc(num_steps * sizeof(int));
	// 			fread(body_ids, sizeof(int), num_steps, file);
	// 			seq_info.spec_seq.bodies = malloc((num_steps) * sizeof(Body *));
	// 			for(int i = 0; i < num_steps; i++)
	// 				seq_info.spec_seq.bodies[i] = system->bodies[body_ids[i]];
	// 			free(body_ids);
	// 			seq_info.spec_seq.system = system;
	// 		}
	//
	// 		int buf;
	// 		fread(&buf, sizeof(int), 1, file);
	// 		if(buf != -1) {
	// 			printf("Problems reading itinerary file (Body list or header wrong)\n");
	// 		}
	// 		break;
	// 	case 4:
	// 		int calc_type4;
	// 		fread(&calc_type4, sizeof(int), 1, file);
	// 		seq_info.to_target.type = calc_type4;
	//
	// 		if(calc_type4 == ITIN_SEQ_INFO_TO_TARGET) {
	// 			int num_flyby_bodies;
	// 			fread(&num_flyby_bodies, sizeof(int), 1, file);
	// 			seq_info.to_target.num_flyby_bodies = num_flyby_bodies;
	// 			int *body_ids = malloc((num_flyby_bodies + 2) * sizeof(int));
	// 			fread(body_ids, sizeof(int), num_flyby_bodies + 2, file);
	// 			seq_info.to_target.flyby_bodies = malloc((num_flyby_bodies) * sizeof(Body*));
	// 			seq_info.to_target.dep_body = system->bodies[body_ids[0]];
	// 			seq_info.to_target.arr_body = system->bodies[body_ids[1]];
	// 			for(int i = 0; i < num_flyby_bodies; i++) seq_info.to_target.flyby_bodies[i] = system->bodies[body_ids[i+2]];
	// 			free(body_ids);
	// 			seq_info.to_target.system = system;
	// 		} else if(calc_type4 == ITIN_SEQ_INFO_SPEC_SEQ){
	// 			int num_steps;
	// 			fread(&num_steps, sizeof(int), 1, file);
	// 			seq_info.spec_seq.num_steps = num_steps;
	// 			int *body_ids = malloc(num_steps * sizeof(int));
	// 			fread(body_ids, sizeof(int), num_steps, file);
	// 			seq_info.spec_seq.bodies = malloc((num_steps) * sizeof(Body*));
	// 			for(int i = 0; i < num_steps; i++) seq_info.spec_seq.bodies[i] = system->bodies[body_ids[i]];
	// 			free(body_ids);
	// 			seq_info.spec_seq.system = system;
	// 		}
	//
	// 		fread(&buf, sizeof(int), 1, file);
	// 		if(buf != -1) {
	// 			printf("Problems reading itinerary file (Body list or header wrong)\n");
	// 		}
	// 		break;
	// }
	// return seq_info;
}