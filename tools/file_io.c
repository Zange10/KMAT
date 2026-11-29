#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <ctype.h>
#include <gtk/gtk.h>

#include "file_io.h"
#include "file_io/file_io_versions.h"
#include "file_io/file_io_itinstep.h"
#include "file_io/file_io_celestial_system.h"
#include "orbitlib_fileio.h"
#include "file_io/file_io_calcdata.h"
#include "file_io/file_io_readwrite.h"


void create_directory_if_not_exists(const char *path) {
	if (!g_file_test(path, G_FILE_TEST_EXISTS)) {
		GError *error = NULL;
		if (g_mkdir_with_parents(path, 0755) == -1) {
			g_warning("Failed to create directory: %s", error->message);
			g_error_free(error);
		}
	}
}


void write_csv(char fields[], double data[]) {
    
    time_t currtime;
    time(&currtime);
    struct tm now = *gmtime(&currtime);
    char filename[19];  // 14 for date + 4 for .csv + 1 for string terminator
    sprintf(filename, "%04d%02d%02d%02d%02d%02d.csv", now.tm_year+1900, now.tm_mon, now.tm_mday,now.tm_hour, now.tm_min, now.tm_sec);

    // -------------------

    int n_fields = amt_of_fields(fields);

    FILE *file;
    file = fopen(filename,"w");

    fprintf(file,"%s\n", fields);

    for(int i = 1; i < data[0]; i+=n_fields) {   // data[0] amount of data points in data
        for(int j = 0; j < n_fields-1; j++) fprintf(file, "%f,",data[i+j]);
        fprintf(file, "%f\n", data[i+n_fields-1]);
    }

    fclose(file);
}

int amt_of_fields(char *fields) {
    int c = 1;
    int i = 0;
    do {
        if(fields[i] == ',') c++;
        i++;
    } while(fields[i] != 0);    // 0 = NULL Terminator for strings
    return c;
}


/*********************************************************************
 *                       STORING ITINS
 *********************************************************************/

void store_itineraries_in_bfile(struct ItinStep **departures, int num_nodes, int num_deps, int num_itins, Itin_Calc_Data calc_data, CelestSystem *system, char *filepath, int file_version) {
	BinVersions bin_versions = get_itins_file_bin_versions_from_file_version(get_current_bin_file_version());
	if(bin_versions.file_version < 0) return;

	// Check if the string ends with ".itins"
	if (strlen(filepath) >= 6 && strcmp(filepath + strlen(filepath) - 6, ".itins") != 0) {
		// If not, append ".itins" to the string
		strcat(filepath, ".itins");
	}

	ItinFileHeaderData header_data = {
		.file_type = BIN_FILE_TYPE_ITINS,
		.file_version = bin_versions.file_version,
		.initial_file_version = file_version,
		.num_deps = num_deps,
		.num_itins = num_itins,
		.num_nodes = num_nodes,
		.valid = true
	};

	FILE *file = fopen(filepath, "wb");

	store_header_in_bfile(file, header_data, bin_versions.header_version);
	store_celestial_system_in_bfile(file, system, bin_versions.system_version, bin_versions.body_version);
	store_calcdata_in_bfile(file, calc_data, bin_versions.calcdata_version);
	for(int i = 0; i < num_deps; i++) {
		store_steps_in_bfile(file, departures[i], system, bin_versions.itin_step_version);
	}

	fclose(file);
}


void store_single_itinerary_in_bfile(struct ItinStep *itin, CelestSystem *system, char *filepath) {
	BinVersions bin_versions = get_itins_file_bin_versions_from_file_version(get_current_bin_file_version());
	if(bin_versions.file_version < 0) return;

	// Check if the string ends with ".itins"
	if (strlen(filepath) >= 5 && strcmp(filepath + strlen(filepath) - 5, ".itin") != 0) {
		// If not, append ".itins" to the string
		strcat(filepath, ".itin");
	}


	ItinFileHeaderData header_data = {
		.file_type = BIN_FILE_TYPE_ITIN,
		.file_version = bin_versions.file_version,
		.initial_file_version = bin_versions.file_version,
		.num_deps = 1,
		.num_itins = 1,
		.num_nodes = get_total_number_of_stored_steps(itin),
		.valid = true
	};

	FILE *file = fopen(filepath, "wb");

	store_header_in_bfile(file, header_data, bin_versions.header_version);
	store_celestial_system_in_bfile(file, system, bin_versions.system_version, bin_versions.body_version);
	store_single_itin_seq_in_bfile(file, system, itin);
	store_steps_in_bfile(file, itin, system, bin_versions.itin_step_version);

	fclose(file);
}


/*********************************************************************
 *                       LOADING ITINS
 *********************************************************************/

ItinsLoadFileResults load_itineraries_from_bfile(char *filepath, bool is_single_itin) {
	ItinFileHeaderData header_data;
	CelestSystem *system;
	Itin_Calc_Data calc_data = {.max_dur = -1};
	struct ItinStep **departures = NULL;
	struct ItinStep *departure = NULL;
	Body **bodies;

	FILE *file = fopen(filepath,"rb");


	/*
	 * V0:
	 * header  |  system  | step bodies  |  -1  |  itineraries
	 *
	 * V1:
	 * header  |  system  | step bodies  |  -1  |  itineraries
	 *
	 * V2:
	 * header  | -1  |  system | itineraries
	 *
	 * V3:
	 * header  |  calcdata  |  system  |  seq_info  |  -1  |  itineraries
	 *
	 * V4:
	 * header  |  calcdata  |  system  |  seq_info  |  -1  |  itineraries
	 *
	 * V5:
	 * header  |  calcdata  |  system  |  seq_info  |  -1  |  itineraries
	 *
	 * V6:
	 * header  |  system  |  calcdata*  |  itineraries
	 *
	 *
	 *
	*/

	// HEADER
	header_data = load_header_from_bfile(file, is_single_itin);
	BinVersions bin_versions = get_itins_file_bin_versions_from_file_version(header_data.file_version);


	// CALC DATA VERSION 3, 4 AND 5
	if(header_data.file_version >= 3 && header_data.file_version <= 5) {
		calc_data = load_calcdata_from_bfile(file, bin_versions.calcdata_version, NULL);
	}


	// CELESTIAL SYSTEM
	system = load_celestial_system_from_bfile(file, bin_versions.system_version, bin_versions.body_version);


	if(header_data.file_version >= 3 && header_data.file_version <= 5) {
		calc_data.min_dep_t -= system->ut0*86400;	// correction that could not have been done before system was initialized
		calc_data.max_dep_t -= system->ut0*86400;	// correction that could not have been done before system was initialized
		calc_data.max_arr_t -= system->ut0*86400;	// correction that could not have been done before system was initialized
	}


	// ITINERARY SEQUENCE & CALC DATA
	if(header_data.file_type == BIN_FILE_TYPE_ITIN) {
		int *bodies_id = load_single_itin_seq_from_bfile(file, header_data.num_nodes, bin_versions.file_version);
		bodies = malloc(header_data.num_nodes*sizeof(Body *));
		for(int i = 0; i < header_data.num_nodes; i++) {
			if(bodies_id[i] >= 0) bodies[i] = system->bodies[bodies_id[i]];
			else bodies[i] = NULL;
		}
		free(bodies_id);

	} else {
		if(header_data.file_version >= 3 && header_data.file_version <= 5) {
			calc_data.seq_info = load_seqinfo_from_old_bfile(file, system);
		} else if(header_data.file_version == 6) {
			calc_data = load_calcdata_from_bfile(file, bin_versions.calcdata_version, system);
		}
	}


	// STEP LOADING
	if(header_data.file_type == BIN_FILE_TYPE_ITIN) {
		departure = load_steps_from_bfile(file, system, bin_versions.itin_step_version);
	} else {
		departures = malloc(header_data.num_deps*sizeof(struct ItinStep *));
		for(int i = 0; i < header_data.num_deps; i++) {
			departures[i] = load_steps_from_bfile(file, system, bin_versions.itin_step_version);
		}
	}


	// FIX VERSION 0 BODIES
	if(bin_versions.file_version <= 1) {
		struct ItinStep *ptr = departure;
		Body **b_ptr = bodies;
		while(ptr) {
			ptr->body = *b_ptr;
			if(ptr->next && ptr->next[0]) ptr = ptr->next[0];
			else break;
			b_ptr = b_ptr+1;
		}
	}

	if(header_data.num_itins < 0) {
		header_data.num_itins = 0;
		for(int i = 0; i < header_data.num_deps; i++) header_data.num_itins += get_number_of_itineraries(departures[i]);
	}

	// STORE RESULTS
	ItinsLoadFileResults results;
	if(header_data.file_type == BIN_FILE_TYPE_ITIN) {
		results.header = header_data;
		results.system = system;
		results.itin.bodies = bodies;
		results.itin.departure = departure;
	} else {
		results.header = header_data;
		results.system = system;
		results.itins.departures = departures;
		results.itins.calc_data = calc_data;
	}

	fclose(file);
	return results;
}


/*********************************************************************
 *                 Multi-Itinerary Binary Storing
 *********************************************************************/
// union CalcDataBin {
// 	struct CalcDataBinV1 {
// 		double jd_min_dep;
// 		double jd_max_dep;
// 		double jd_max_arr;
// 		double max_duration;
// 		double step_dep_date;
// 		int num_deps_per_date;
// 		int max_num_waiting_orbits;
// 		struct Dv_Filter dv_filter;
// 	} v1;
//
// 	struct CalcDataBinV2 {
// 		double jd_min_dep;
// 		double jd_max_dep;
// 		double jd_max_arr;
// 		double max_duration;
// 		double step_dep_date;
// 		int num_deps_per_date;
// 		int max_num_waiting_orbits;
// 		struct Dv_Filter dv_filter;
// 		struct Calc_Acc calc_acc;
// 	} v2;
// };
//
//
// union ItinStepBinHeader {
// 	struct ItinStepBinHeaderValid {
// 		int *ptr;
// 	} is_valid;
//
// 	struct ItinStepBinHeaderV2 {
// 		int num_nodes, num_deps;
// 	} v2;
//
// 	struct ItinStepBinHeaderV3 {
// 		int num_nodes, num_deps, num_itins;
// 		struct CalcDataBinV1 calc_data;
// 	} v3;
//
// 	struct ItinStepBinHeaderV4 {
// 		int num_nodes, num_deps, num_itins;
// 		struct CalcDataBinV2 calc_data;
// 	} v4;
// };
//
// union ItinStepBin {
// 	struct ItinStepBinValid {
// 		int *ptr;
// 	} is_valid;
//
// 	struct ItinStepBinT0 {
// 		Vector3 r;
// 		Vector3 v_dep, v_arr, v_body;
// 		double date;
// 		int num_next_nodes;
// 	} t0;
//
// 	struct ItinStepBinT2 {
// 		double date;
// 		Vector3 r;
// 		Vector3 v_dep, v_arr, v_body;
// 		int body_id;
// 		int num_next_nodes;
// 	} t2;
// };
//
// union ItinStepBin convert_ItinStep_bin(struct ItinStep *step, CelestSystem *system, int step_version) {
// 	union ItinStepBin bin_step;
// 	switch(step_version) {
// 		case 0:	bin_step.t0.r = step->r;
// 				bin_step.t0.v_dep = step->v_dep;
// 				bin_step.t0.v_arr = step->v_arr;
// 				bin_step.t0.v_body = step->v_body;
// 				bin_step.t0.date = step->date;
// 				bin_step.t0.num_next_nodes = step->num_next_nodes;
// 				break;
// 		case 2:	bin_step.t2.r = step->r;
// 				bin_step.t2.v_dep = step->v_dep;
// 				bin_step.t2.v_arr = step->v_arr;
// 				bin_step.t2.v_body = step->v_body;
// 				bin_step.t2.date = step->date;
// 				bin_step.t2.body_id = get_body_system_id(step->body, system);
// 				bin_step.t2.num_next_nodes = step->num_next_nodes;
// 				break;
// 		default: bin_step = (union ItinStepBin) {0}; break;
// 	}
//
// 	return bin_step;
// }
//
// void store_step_in_bfile(struct ItinStep *step, CelestSystem *system, FILE *file, int step_version) {
// 	union ItinStepBin bin_step;
// 	switch(step_version) {
// 		case 0:	bin_step = convert_ItinStep_bin(step, system, step_version);
// 				fwrite(&bin_step.t0, sizeof(struct ItinStepBinT0), 1, file);
// 				break;
// 		case 2: bin_step = convert_ItinStep_bin(step, system, step_version);
// 				fwrite(&bin_step.t2, sizeof(struct ItinStepBinT2), 1, file);
// 				break;
// 		default: break;
// 	}
// 	for(int i = 0; i < step->num_next_nodes; i++) {
// 		store_step_in_bfile(step->next[i], system, file, step_version);
// 	}
// }
//
// void store_itineraries_in_bfile_(struct ItinStep **departures, int num_nodes, int num_deps, int num_itins, Itin_Calc_Data calc_data, CelestSystem *system, char *filepath, int file_version) {
// 	BinVersions bin_versions = get_itins_file_bin_versions_from_file_version(file_version);
// 	if(bin_versions.file_version < 0) return;
//
// 	// Check if the string ends with ".itins"
// 	if (strlen(filepath) >= 6 && strcmp(filepath + strlen(filepath) - 6, ".itins") != 0) {
// 		// If not, append ".itins" to the string
// 		strcat(filepath, ".itins");
// 	}
//
// 	FILE *file = fopen(filepath, "wb");
// 	fwrite(&file_version, sizeof(int), 1, file);
//
// 	union ItinStepBinHeader bin_header;
// 	int end_of_header_designator = -1;
// 	switch(bin_versions.header_version) {
// 		case 3:	bin_header.v3.num_nodes = num_nodes;
// 				bin_header.v3.num_deps = num_deps;
// 				bin_header.v3.num_itins = num_itins;
//
// 				bin_header.v3.calc_data = (struct CalcDataBinV1) {
// 					.jd_min_dep = calc_data.jd_min_dep,
// 					.jd_max_dep = calc_data.jd_max_dep,
// 					.jd_max_arr = calc_data.jd_max_arr,
// 					.max_duration = calc_data.max_duration,
// 					.step_dep_date = calc_data.step_dep_date,
// 					.num_deps_per_date = calc_data.num_deps_per_date,
// 					.max_num_waiting_orbits = calc_data.max_num_waiting_orbits,
// 					.dv_filter = calc_data.dv_filter
// 				};
//
// 				printf("Filesize: ~%.3f MB\n", (double) num_nodes*sizeof(struct ItinStepBinT2)/1e6);
//
// 				fwrite(&bin_header.v3, sizeof(struct ItinStepBinHeaderV3), 1, file);
//
// 				store_celestial_system_in_bfile(system, file, bin_versions);
// 				if(calc_data.seq_info.to_target.type == ITIN_SEQ_INFO_TO_TARGET) {
// 					fwrite(&calc_data.seq_info.to_target.type, sizeof(int), 1, file);
// 					fwrite(&calc_data.seq_info.to_target.num_flyby_bodies, sizeof(int), 1, file);
// 					int *body_ids = malloc((calc_data.seq_info.to_target.num_flyby_bodies + 2) * sizeof(int));
// 					body_ids[0] = get_body_system_id(calc_data.seq_info.to_target.dep_body, system);
// 					body_ids[1] = get_body_system_id(calc_data.seq_info.to_target.arr_body, system);
// 					for(int i = 0; i < calc_data.seq_info.to_target.num_flyby_bodies; i++) body_ids[i+2] = get_body_system_id(calc_data.seq_info.to_target.flyby_bodies[i], system);
// 					fwrite(body_ids, sizeof(int), calc_data.seq_info.to_target.num_flyby_bodies + 2, file);
// 					free(body_ids);
// 				} else {
// 					fwrite(&calc_data.seq_info.spec_seq.type, sizeof(int), 1, file);
// 					fwrite(&calc_data.seq_info.spec_seq.num_steps, sizeof(int), 1, file);
// 					int *body_ids = malloc((calc_data.seq_info.spec_seq.num_steps) * sizeof(int));
// 					for(int i = 0; i < calc_data.seq_info.spec_seq.num_steps; i++) body_ids[i] = get_body_system_id(calc_data.seq_info.spec_seq.bodies[i], system);
// 					fwrite(body_ids, sizeof(int), calc_data.seq_info.spec_seq.num_steps, file);
// 					free(body_ids);
// 				}
//
// 				fwrite(&end_of_header_designator, sizeof(int), 1, file);
//
// 				for(int i = 0; i < num_deps; i++) {
// 					store_step_in_bfile(departures[i], system, file, bin_versions.itin_step_version);
// 				}
// 				break;
// 		case 4:	bin_header.v4.num_nodes = num_nodes;
// 			bin_header.v4.num_deps = num_deps;
// 			bin_header.v4.num_itins = num_itins;
//
// 			bin_header.v4.calc_data = (struct CalcDataBinV2) {
// 					.jd_min_dep = calc_data.jd_min_dep,
// 					.jd_max_dep = calc_data.jd_max_dep,
// 					.jd_max_arr = calc_data.jd_max_arr,
// 					.max_duration = calc_data.max_duration,
// 					.step_dep_date = calc_data.step_dep_date,
// 					.num_deps_per_date = calc_data.num_deps_per_date,
// 					.max_num_waiting_orbits = calc_data.max_num_waiting_orbits,
// 					.dv_filter = calc_data.dv_filter,
// 					.calc_acc = calc_data.calc_acc
// 			};
//
// 			printf("Filesize: ~%.3f MB\n", (double) num_nodes*sizeof(struct ItinStepBinT2)/1e6);
//
// 			fwrite(&bin_header.v4, sizeof(struct ItinStepBinHeaderV4), 1, file);
//
// 			store_celestial_system_in_bfile(system, file, bin_versions);
// 			if(calc_data.seq_info.to_target.type == ITIN_SEQ_INFO_TO_TARGET) {
// 				fwrite(&calc_data.seq_info.to_target.type, sizeof(int), 1, file);
// 				fwrite(&calc_data.seq_info.to_target.num_flyby_bodies, sizeof(int), 1, file);
// 				int *body_ids = malloc((calc_data.seq_info.to_target.num_flyby_bodies + 2) * sizeof(int));
// 				body_ids[0] = get_body_system_id(calc_data.seq_info.to_target.dep_body, system);
// 				body_ids[1] = get_body_system_id(calc_data.seq_info.to_target.arr_body, system);
// 				for(int i = 0; i < calc_data.seq_info.to_target.num_flyby_bodies; i++) body_ids[i+2] = get_body_system_id(calc_data.seq_info.to_target.flyby_bodies[i], system);
// 				fwrite(body_ids, sizeof(int), calc_data.seq_info.to_target.num_flyby_bodies + 2, file);
// 				free(body_ids);
// 			} else {
// 				fwrite(&calc_data.seq_info.spec_seq.type, sizeof(int), 1, file);
// 				fwrite(&calc_data.seq_info.spec_seq.num_steps, sizeof(int), 1, file);
// 				int *body_ids = malloc((calc_data.seq_info.spec_seq.num_steps) * sizeof(int));
// 				for(int i = 0; i < calc_data.seq_info.spec_seq.num_steps; i++) body_ids[i] = get_body_system_id(calc_data.seq_info.spec_seq.bodies[i], system);
// 				fwrite(body_ids, sizeof(int), calc_data.seq_info.spec_seq.num_steps, file);
// 				free(body_ids);
// 			}
//
// 			fwrite(&end_of_header_designator, sizeof(int), 1, file);
//
// 			for(int i = 0; i < num_deps; i++) {
// 				store_step_in_bfile(departures[i], system, file, bin_versions.itin_step_version);
// 			}
// 			break;
// 		default: bin_header.is_valid.ptr = NULL;
// 	}
// 	// ---------------------------------------------------
//
// 	fclose(file);
// }


/*********************************************************************
 *                 Multi-Itinerary Binary Loading
 *********************************************************************/

// void convert_bin_ItinStep(union ItinStepBin bin_step, struct ItinStep *step, struct Body *body, CelestSystem *system, int step_version) {
// 	switch(step_version) {
// 		case 0:	step->body = body;
// 				step->r = bin_step.t0.r;
// 				step->v_arr = bin_step.t0.v_arr;
// 				step->v_body = bin_step.t0.v_body;
// 				step->v_dep = bin_step.t0.v_dep;
// 				step->date = bin_step.t0.date;
// 				step->num_next_nodes = bin_step.t0.num_next_nodes;
// 				break;
// 		case 2:	step->body = system->bodies[bin_step.t2.body_id];
// 				step->r = bin_step.t2.r;
// 				step->v_arr = bin_step.t2.v_arr;
// 				step->v_body = bin_step.t2.v_body;
// 				step->v_dep = bin_step.t2.v_dep;
// 				step->date = bin_step.t2.date;
// 				step->num_next_nodes = bin_step.t2.num_next_nodes;
// 				break;
// 		default: break;
// 	}
// }
//
// void load_step_from_bfile(struct ItinStep *step, FILE *file, struct Body **body, CelestSystem *system, int step_version) {
// 	union ItinStepBin bin_step;
//
// 	switch(step_version) {
// 		case 0:	fread(&bin_step.t0, sizeof(struct ItinStepBinT0), 1, file);
// 				convert_bin_ItinStep(bin_step, step, body[0], system, step_version);
// 				break;
// 		case 2:	fread(&bin_step.t2, sizeof(struct ItinStepBinT2), 1, file);
// 				convert_bin_ItinStep(bin_step, step, NULL, system, step_version);
// 				break;
// 		default: break;
// 	}
//
// 	if(step->num_next_nodes > 1e6) return;	// avoid overflows
//
// 	if(step->num_next_nodes > 0)
// 		step->next = (struct ItinStep **) malloc(step->num_next_nodes * sizeof(struct ItinStep *));
// 	else step->next = NULL;
//
// 	for(int i = 0; i < step->num_next_nodes; i++) {
// 		step->next[i] = (struct ItinStep *) malloc(sizeof(struct ItinStep));
// 		step->next[i]->prev = step;
// 		load_step_from_bfile(step->next[i], file, body == NULL ? NULL : body + 1, system, step_version);
// 	}
// }

// ItinStepBinHeaderData get_itins_bfile_header(FILE *file) {
// 	int file_version;
// 	BinVersions bin_versions;
// 	union ItinStepBinHeader bin_header;
// 	fread(&file_version, sizeof(int), 1, file);
// 	ItinStepBinHeaderData header_data = {.file_version = file_version, .num_deps = -1, .calc_data.seq_info.to_target.type = -1};
//
// 	bin_versions = get_itins_file_bin_versions_from_file_version(file_version);
//
// 	int buf;
// 	switch(bin_versions.header_version) {
// 		case 2:	fread(&bin_header.v2, sizeof(struct ItinStepBinHeaderV2), 1, file);
// 				// avoid overflows
// 				if(bin_header.v2.num_deps > 1e10) return header_data;
// 				header_data.num_deps = bin_header.v2.num_deps;
// 				header_data.num_nodes = bin_header.v2.num_nodes;
//
// 				fread(&buf, sizeof(int), 1, file);
//
// 				if(buf != -1) {
// 					printf("Problems reading itinerary file (Body list or header wrong)\n");
// 					fclose(file);
// 					header_data.num_deps = -1;
// 					return header_data;
// 				}
//
// 				header_data.system = load_celestial_system_from_bfile(file, bin_versions);
// 				break;
// 		case 3: fread(&bin_header.v3, sizeof(struct ItinStepBinHeaderV3), 1, file);
// 				// avoid overflows
// 				if(bin_header.v3.num_deps > 1e10)  return header_data;
// 				header_data.num_deps = bin_header.v3.num_deps;
// 				header_data.num_nodes = bin_header.v3.num_nodes;
// 				header_data.num_itins = bin_header.v3.num_itins;
// 				header_data.calc_data.jd_min_dep = bin_header.v3.calc_data.jd_min_dep;
// 				header_data.calc_data.jd_max_dep = bin_header.v3.calc_data.jd_max_dep;
// 				header_data.calc_data.jd_max_arr = bin_header.v3.calc_data.jd_max_arr;
// 				header_data.calc_data.max_duration = bin_header.v3.calc_data.max_duration;
// 				header_data.calc_data.dv_filter = bin_header.v3.calc_data.dv_filter;
// 				header_data.calc_data.max_num_waiting_orbits = bin_header.v3.calc_data.max_num_waiting_orbits;
// 				header_data.calc_data.step_dep_date = bin_header.v3.calc_data.step_dep_date;
// 				header_data.calc_data.num_deps_per_date = bin_header.v3.calc_data.num_deps_per_date;
//
// 				header_data.system = load_celestial_system_from_bfile(file, bin_versions);
//
// 				int calc_type3;
// 				fread(&calc_type3, sizeof(int), 1, file);
// 				header_data.calc_data.seq_info.to_target.type = calc_type3;
//
// 				if(calc_type3 == ITIN_SEQ_INFO_TO_TARGET) {
// 					int num_flyby_bodies;
// 					fread(&num_flyby_bodies, sizeof(int), 1, file);
// 					header_data.calc_data.seq_info.to_target.num_flyby_bodies = num_flyby_bodies;
// 					int *body_ids = malloc((num_flyby_bodies + 2) * sizeof(int));
// 					fread(body_ids, sizeof(int), num_flyby_bodies + 2, file);
// 					header_data.calc_data.seq_info.to_target.flyby_bodies = malloc((num_flyby_bodies) * sizeof(struct Body*));
// 					header_data.calc_data.seq_info.to_target.dep_body = header_data.system->bodies[body_ids[0]];
// 					header_data.calc_data.seq_info.to_target.arr_body = header_data.system->bodies[body_ids[1]];
// 					for(int i = 0; i < num_flyby_bodies; i++) header_data.calc_data.seq_info.to_target.flyby_bodies[i] = header_data.system->bodies[body_ids[i+2]];
// 					free(body_ids);
// 					header_data.calc_data.seq_info.to_target.system = header_data.system;
// 				} else if(calc_type3 == ITIN_SEQ_INFO_SPEC_SEQ){
// 					int num_steps;
// 					fread(&num_steps, sizeof(int), 1, file);
// 					header_data.calc_data.seq_info.spec_seq.num_steps = num_steps;
// 					int *body_ids = malloc(num_steps * sizeof(int));
// 					fread(body_ids, sizeof(int), num_steps, file);
// 					header_data.calc_data.seq_info.spec_seq.bodies = malloc((num_steps) * sizeof(struct Body*));
// 					for(int i = 0; i < num_steps; i++) header_data.calc_data.seq_info.spec_seq.bodies[i] = header_data.system->bodies[body_ids[i]];
// 					free(body_ids);
// 					header_data.calc_data.seq_info.spec_seq.system = header_data.system;
// 				} else {
// 					free_celestial_system(header_data.system);
// 					header_data.num_deps = -1;
// 					return header_data;
// 				}
//
// 				fread(&buf, sizeof(int), 1, file);
//
// 				if(buf != -1) {
// 					printf("Problems reading itinerary file (Body list or header wrong)\n");
// 					fclose(file);
// 					free_celestial_system(header_data.system);
// 					if(header_data.calc_data.seq_info.to_target.type == ITIN_SEQ_INFO_TO_TARGET) free(header_data.calc_data.seq_info.to_target.flyby_bodies);
// 					if(header_data.calc_data.seq_info.spec_seq.type == ITIN_SEQ_INFO_SPEC_SEQ) free(header_data.calc_data.seq_info.spec_seq.bodies);
// 					header_data.num_deps = -1;
// 					return header_data;
// 				}
// 				break;
// 		case 4: fread(&bin_header.v4, sizeof(struct ItinStepBinHeaderV4), 1, file);
// 			// avoid overflows
// 			if(bin_header.v4.num_deps > 1e10)  return header_data;
// 			header_data.num_deps = bin_header.v4.num_deps;
// 			header_data.num_nodes = bin_header.v4.num_nodes;
// 			header_data.num_itins = bin_header.v4.num_itins;
// 			header_data.calc_data.jd_min_dep = bin_header.v4.calc_data.jd_min_dep;
// 			header_data.calc_data.jd_max_dep = bin_header.v4.calc_data.jd_max_dep;
// 			header_data.calc_data.jd_max_arr = bin_header.v4.calc_data.jd_max_arr;
// 			header_data.calc_data.max_duration = bin_header.v4.calc_data.max_duration;
// 			header_data.calc_data.dv_filter = bin_header.v4.calc_data.dv_filter;
// 			header_data.calc_data.calc_acc = bin_header.v4.calc_data.calc_acc;
// 			header_data.calc_data.max_num_waiting_orbits = bin_header.v4.calc_data.max_num_waiting_orbits;
// 			header_data.calc_data.step_dep_date = bin_header.v4.calc_data.step_dep_date;
// 			header_data.calc_data.num_deps_per_date = bin_header.v4.calc_data.num_deps_per_date;
//
// 			header_data.system = load_celestial_system_from_bfile(file, bin_versions);
//
// 			int calc_type4;
// 			fread(&calc_type4, sizeof(int), 1, file);
// 			header_data.calc_data.seq_info.to_target.type = calc_type4;
//
// 			if(calc_type4 == ITIN_SEQ_INFO_TO_TARGET) {
// 				int num_flyby_bodies;
// 				fread(&num_flyby_bodies, sizeof(int), 1, file);
// 				header_data.calc_data.seq_info.to_target.num_flyby_bodies = num_flyby_bodies;
// 				int *body_ids = malloc((num_flyby_bodies + 2) * sizeof(int));
// 				fread(body_ids, sizeof(int), num_flyby_bodies + 2, file);
// 				header_data.calc_data.seq_info.to_target.flyby_bodies = malloc((num_flyby_bodies) * sizeof(struct Body*));
// 				header_data.calc_data.seq_info.to_target.dep_body = header_data.system->bodies[body_ids[0]];
// 				header_data.calc_data.seq_info.to_target.arr_body = header_data.system->bodies[body_ids[1]];
// 				for(int i = 0; i < num_flyby_bodies; i++) header_data.calc_data.seq_info.to_target.flyby_bodies[i] = header_data.system->bodies[body_ids[i+2]];
// 				free(body_ids);
// 				header_data.calc_data.seq_info.to_target.system = header_data.system;
// 			} else if(calc_type4 == ITIN_SEQ_INFO_SPEC_SEQ){
// 				int num_steps;
// 				fread(&num_steps, sizeof(int), 1, file);
// 				header_data.calc_data.seq_info.spec_seq.num_steps = num_steps;
// 				int *body_ids = malloc(num_steps * sizeof(int));
// 				fread(body_ids, sizeof(int), num_steps, file);
// 				header_data.calc_data.seq_info.spec_seq.bodies = malloc((num_steps) * sizeof(struct Body*));
// 				for(int i = 0; i < num_steps; i++) header_data.calc_data.seq_info.spec_seq.bodies[i] = header_data.system->bodies[body_ids[i]];
// 				free(body_ids);
// 				header_data.calc_data.seq_info.spec_seq.system = header_data.system;
// 			} else {
// 				free_celestial_system(header_data.system);
// 				header_data.num_deps = -1;
// 				return header_data;
// 			}
//
// 			fread(&buf, sizeof(int), 1, file);
//
// 			if(buf != -1) {
// 				printf("Problems reading itinerary file (Body list or header wrong)\n");
// 				fclose(file);
// 				free_celestial_system(header_data.system);
// 				if(header_data.calc_data.seq_info.to_target.type == ITIN_SEQ_INFO_TO_TARGET) free(header_data.calc_data.seq_info.to_target.flyby_bodies);
// 				if(header_data.calc_data.seq_info.spec_seq.type == ITIN_SEQ_INFO_SPEC_SEQ) free(header_data.calc_data.seq_info.spec_seq.bodies);
// 				header_data.num_deps = -1;
// 				return header_data;
// 			}
// 			break;
// 	}
// 	return header_data;
// }

void print_file_header_and_calc_data_to_string(char *string, ItinsLoadFileResults file_data, DateSystem date_system) {
	ItinFileHeaderData header = file_data.header;
	CelestSystem *system = file_data.system;

	sprintf(string, "Number of stored nodes: %d\n", header.num_nodes);
	sprintf(string, "%sNumber of Departures: %d\n", string, header.num_deps);
	if(header.file_version > 2) {
		Itin_Calc_Data calc_data = file_data.itins.calc_data;
		sprintf(string, "%sNumber of Itineraries: %d\n\n", string, header.num_itins);
		char date_string[32];
		date_to_string(convert_JD_date(seconds2epoch(calc_data.min_dep_t, system->ut0, date_system), date_system), date_string, 1);
		sprintf(string, "%sMin departure date: %s\n", string, date_string);
		date_to_string(convert_JD_date(seconds2epoch(calc_data.max_dep_t, system->ut0, date_system), date_system), date_string, 1);
		sprintf(string, "%sMax departure date: %s\n", string, date_string);
		date_to_string(convert_JD_date(seconds2epoch(calc_data.max_arr_t, system->ut0, date_system), date_system), date_string, 1);
		sprintf(string, "%sMax arrival date: %s\n", string, date_string);
		sprintf(string, "%sMax duration: %.2f days\n", string, calc_data.max_dur/secs_per_day(date_system));
		sprintf(string, "%sDep date step: %.4f days\n", string, calc_data.dep_date_step/secs_per_day(date_system));
		sprintf(string, "%sNum of deps per date: %d\n", string, calc_data.num_transfer_per_dep);
		sprintf(string, "%sMax num of waiting orbits: %d\n", string, calc_data.max_num_lambert_revolutions);
		sprintf(string, "%sMax tot dv: %.0f m/s\n", string, calc_data.dv_filter.max_totdv);
		sprintf(string, "%sMax dep dv: %.0f m/s\n", string, calc_data.dv_filter.max_depdv);
		sprintf(string, "%sMax sat dv: %.0f m/s\n", string, calc_data.dv_filter.max_satdv);
		if(header.file_version >= 5) {
			sprintf(string, "%sLambert accuracy: %.2e s\n", string, calc_data.calc_acc.lambert);
			sprintf(string, "%sFly-by Pos accuracy: %.2e m\n", string, calc_data.calc_acc.fb_finder);
		} else {
			sprintf(string, "%sLambert accuracy: %.2e s\n", string, 1.0);
			sprintf(string, "%sFly-by Pos accuracy: %.2e m\n", string, 1.0);
		}
		sprintf(string, "%sDeparture Periapsis: %.0fkm\n", string, calc_data.dv_filter.dep_periapsis / 1e3);
		sprintf(string, "%sArrival Periapsis: %.0fkm\n", string, calc_data.dv_filter.arr_periapsis / 1e3);
		if(calc_data.dv_filter.last_transfer_type == TF_FLYBY)
			sprintf(string, "%sLast transfer type: Fly-By\n", string);
		if(calc_data.dv_filter.last_transfer_type == TF_CAPTURE)
			sprintf(string, "%sLast transfer type: Capture\n", string);
		if(calc_data.dv_filter.last_transfer_type == TF_CIRC)
			sprintf(string, "%sLast transfer type: Circularization\n", string);

		if(calc_data.seq_info.to_target.type == ITIN_SEQ_INFO_TO_TARGET) {
			sprintf(string, "%sDeparture body: %s\n", string, calc_data.seq_info.to_target.dep_body->name);
			sprintf(string, "%sArrival body: %s\n", string, calc_data.seq_info.to_target.arr_body->name);
			sprintf(string, "%sAllowed Fly-By bodies:\n", string);
			for(int i = 0; i < calc_data.seq_info.to_target.num_flyby_bodies; i++) sprintf(string, "%s  - %s\n", string, calc_data.seq_info.to_target.flyby_bodies[i]->name);
		} else if(calc_data.seq_info.spec_seq.type == ITIN_SEQ_INFO_SPEC_SEQ) {
			sprintf(string, "%sSequence:\n", string);
			for(int i = 0; i < calc_data.seq_info.spec_seq.num_steps; i++) sprintf(string, "%s  %d. %s\n", string, i+1, calc_data.seq_info.spec_seq.bodies[i]->name);
		}
	} else {
		sprintf(string, "%s\nCan't find further analysis parameters because the analysis file\nwas created in version 1.2.2 or before\n", string);
	}
}

// struct ItinsLoadFileResults load_itineraries_from_bfile(char *filepath) {
// 	struct ItinStep **departures = NULL;
//
// 	FILE *file;
// 	file = fopen(filepath,"rb");
//
// 	ItinStepBinHeaderData header_data = get_itins_bfile_header(file);
// 	BinVersions bin_versions = get_itins_file_bin_versions_from_file_version(header_data.file_version);
//
// 	char header_string[1024];
// 	print_header_data_to_string(header_data, header_string, DATE_ISO);
// 	printf("\n--\n%s--\n", header_string);
//
// 	if(header_data.num_deps < 0) return (struct ItinsLoadFileResults){header_data, NULL};
//
// 	departures = (struct ItinStep **) malloc(header_data.num_deps * sizeof(struct ItinStep *));
//
// 	for(int i = 0; i < header_data.num_deps; i++) {
// 		departures[i] = (struct ItinStep *) malloc(sizeof(struct ItinStep));
// 		departures[i]->prev = NULL;
// 		load_step_from_bfile(departures[i], file, NULL, header_data.system, bin_versions.itin_step_version);
// 	}
// 	// ---------------------------------------------------
//
// 	fclose(file);
// 	return (struct ItinsLoadFileResults){header_data, departures};
// }


/*********************************************************************
 *                 Single Itinerary Binary Storing
 *********************************************************************/
//
// void store_single_itinerary_in_bfile_(struct ItinStep *itin, CelestSystem *system, char *filepath) {
// 	if(itin == NULL) return;
//
// 	int num_nodes = get_num_of_itin_layers(itin);
//
// 	// Check if the string ends with ".itin"
// 	if (strlen(filepath) >= 5 && strcmp(filepath + strlen(filepath) - 5, ".itin") != 0) {
// 		// If not, append ".itin" to the string
// 		strcat(filepath, ".itin");
// 	}
//
//
// 	printf("Storing Itinerary: %s\n", filepath);
//
// 	FILE *file;
// 	file = fopen(filepath,"wb");
//
// 	int file_start = -1;	// num_nodes cannot get negative, therefore (to keep backwards-compatible) set -1 at start to show that next number will be version
// 	fwrite(&file_start, sizeof(int), 1, file);
// 	int file_version = current_itin_file_version->file_version;
// 	fwrite(&file_version, sizeof(int), 1, file);
//
// 	fwrite(&num_nodes, sizeof(int), 1, file);
//
// 	store_celestial_system_in_bfile(system, file, *current_itin_file_version);
//
// 	struct ItinStep *ptr = itin;
//
// 	// same algorithm as layer counter (part of header)
// 	while(ptr != NULL) {
// 		int body_id = (ptr->body != NULL) ? get_body_system_id(ptr->body,system) : -1;
// 		fwrite(&body_id, sizeof(int), 1, file);
// 		if(ptr->next != NULL) ptr = ptr->next[0];
// 		else break;
// 	}
//
// 	int end_of_bodies_designator = -1;
// 	fwrite(&end_of_bodies_designator, sizeof(int), 1, file);
//
// 	ptr = itin;
// 	while(ptr != NULL) {
// 		union ItinStepBin bin_step = convert_ItinStep_bin(ptr, system, current_itin_file_version->itin_step_version);
// 		fwrite(&bin_step.t0, sizeof(struct ItinStepBinT0), 1, file);
// 		if(ptr->next != NULL) ptr = ptr->next[0];
// 		else break;
// 	}
//
// 	fclose(file);
// }



/*********************************************************************
 *                 Single Itinerary Binary Loading
 *********************************************************************/


// struct ItinLoadFileResults load_single_itinerary_from_bfile(char *filepath) {
// 	int num_nodes;
// 	CelestSystem *system;
//
// 	printf("Loading Itinerary: %s\n", filepath);
//
// 	FILE *file;
// 	file = fopen(filepath,"rb");
//
// 	int buf;
// 	fread(&buf, sizeof(int), 1, file);
// 	int file_version = 0;
//
// 	if(buf == -1) {
// 		fread(&file_version, sizeof(int), 1, file);
// 		fread(&num_nodes, sizeof(int), 1, file);
// 	} else num_nodes = buf;
//
// 	BinVersions bin_versions = get_itin_file_bin_versions_from_file_version(file_version);
//
// 	system = load_celestial_system_from_bfile(file, bin_versions);
//
// 	int *bodies_id = (int*) malloc(num_nodes * sizeof(int));
// 	fread(bodies_id, sizeof(int), num_nodes, file);
//
// 	fread(&buf, sizeof(int), 1, file);
//
// 	if(buf != -1) {
// 		printf("Problems reading itinerary file (Body list or header wrong)\n");
// 		fclose(file);
// 		return (struct ItinLoadFileResults) {.itin = NULL, .system = NULL};
// 	}
//
// 	struct ItinStep *itin;
// 	union ItinStepBin bin_step;
// 	struct ItinStep *last_step = NULL;
//
// 	for(int i = 0; i < num_nodes; i++) {
// 		itin = (struct ItinStep*) malloc(sizeof(struct ItinStep));
// 		fread(&bin_step.t0, sizeof(struct ItinStepBinT0), 1, file);
// 		convert_bin_ItinStep(bin_step, itin, system->bodies[bodies_id[i]], system, bin_versions.itin_step_version);
// 		itin->prev = last_step;
// 		itin->next = NULL;
// 		if(last_step != NULL) {
// 			last_step->next = (struct ItinStep**) malloc(sizeof(struct ItinStep*));
// 			last_step->next[0] = itin;
// 		}
// 		last_step = itin;
// 	}
//
// 	fclose(file);
// 	free(bodies_id);
// 	return (struct ItinLoadFileResults) {.itin = itin, .system = system};
// }
