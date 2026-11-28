#include "file_io_header.h"

#include "file_io_readwrite.h"
#include "file_io_versions.h"
#include "orbit_calculator/itin_tool.h"
#include <stddef.h>
#include <string.h>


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
// 	} v3;
// };

bool store_header_in_bfile(FILE *file, ItinFileHeaderData header_data, int header_version) {
	if(header_version == 4) {
		write_u32(file, header_data.file_version);
		write_str(file, "KMATITIN", 8);
		write_u16(file, header_data.initial_file_version);
		write_u16(file, header_data.file_type);
		write_u32(file, header_data.num_nodes);
		write_u32(file, header_data.num_deps);
		write_u32(file, header_data.num_itins);
		write_i32(file, -1);
	} else {
		return false;
	}
	return true;
}



ItinFileHeaderData load_header_from_bfile(FILE *file, bool is_single_itin) {
	ItinFileHeaderData header_data = {-1, -1, -1, -1, -1, -1, false};
	int32_t end_of_header_designator = 0;
	const char target_magic[] = "KMATITIN";

	read_i32(file, &header_data.file_version);
	// was a backwards compatibility measure for file version 1
	if(header_data.file_version == -1) read_i32(file, &header_data.file_version);
	else if(is_single_itin) {
		char magic[8];
		read_str(file, magic, 8);
		bool correct_magic = memcmp(magic, target_magic, 8) == 0;
		rewind(file);
		if(correct_magic) read_i32(file, &header_data.file_version);
		else header_data.file_version = 0;
	}
	int header_version = get_itins_file_bin_versions_from_file_version(header_data.file_version).header_version;

	if(header_version == 0) {
		read_u32(file, &header_data.num_nodes);
		header_data.num_deps = 1;
		header_data.num_itins = 1;
		end_of_header_designator = -1;	// validity checks come later
		header_data.initial_file_version = header_data.file_version;
		header_data.file_type = BIN_FILE_TYPE_ITIN;

	} else if(header_version == 2) {
		fread(&header_data.num_nodes, sizeof(int), 1, file);
		fread(&header_data.num_deps, sizeof(int), 1, file);
		fread(&end_of_header_designator, sizeof(int), 1, file);
		header_data.initial_file_version = header_data.file_version;
		header_data.file_type = BIN_FILE_TYPE_ITINS;

	} else if(header_version == 3) {
		fread(&header_data.num_nodes, sizeof(int), 1, file);
		fread(&header_data.num_deps, sizeof(int), 1, file);
		fread(&header_data.num_itins, sizeof(int), 1, file);
		header_data.initial_file_version = header_data.file_version;
		header_data.file_type = BIN_FILE_TYPE_ITINS;

		// the old implementation used a struct that includes calc data at the end (with a double) creating padding
		struct old_header_struct_temp {int i0, i1, i2; struct CalcData{double d0;} calc_data;};
		size_t offset = offsetof(struct old_header_struct_temp, calc_data);
		size_t already_read = 3 * sizeof(int);
		size_t padding_size = offset-already_read;
		if(padding_size > 0) fseek(file, (long)padding_size, SEEK_CUR);

		end_of_header_designator = -1;	// validity checks come later

	} else if (header_version == 4) {
		char magic[8];
		read_str(file, magic, 8);
		if(memcmp(magic, target_magic, 8) != 0) {
			header_data.valid = false; return header_data;
		}
		read_u16(file, &header_data.initial_file_version);
		read_u16(file, &header_data.file_type);
		read_u32(file, &header_data.num_nodes);
		read_u32(file, &header_data.num_deps);
		read_u32(file, &header_data.num_itins);
		read_i32(file, &end_of_header_designator);
	}

	header_data.valid = end_of_header_designator == -1;
	return header_data;
}


// void store_header_in_bfile_(FILE *file, Itin_Calc_Data calc_data, int num_nodes, int num_deps, int num_itins, int header_version) {
// 	union ItinStepBinHeader bin_header;
// 	switch(header_version) {
// 		case 3:	bin_header.v3.num_nodes = num_nodes;
// 			bin_header.v3.num_deps = num_deps;
// 			bin_header.v3.num_itins = num_itins;
//
// 			bin_header.v3.calc_data = (struct CalcDataBinV1) {
// 				.jd_min_dep = calc_data.jd_min_dep,
// 				.jd_max_dep = calc_data.jd_max_dep,
// 				.jd_max_arr = calc_data.jd_max_arr,
// 				.max_duration = calc_data.max_duration,
// 				.step_dep_date = calc_data.step_dep_date,
// 				.num_deps_per_date = calc_data.num_deps_per_date,
// 				.max_num_waiting_orbits = calc_data.max_num_waiting_orbits,
// 				.dv_filter = calc_data.dv_filter
// 			};
//
// 			fwrite(&bin_header.v3, sizeof(struct ItinStepBinHeaderV3), 1, file);
// 			break;
// 		case 4:	bin_header.v4.num_nodes = num_nodes;
// 			bin_header.v4.num_deps = num_deps;
// 			bin_header.v4.num_itins = num_itins;
//
// 			bin_header.v4.calc_data = (struct CalcDataBinV2) {
// 				.jd_min_dep = calc_data.jd_min_dep,
// 				.jd_max_dep = calc_data.jd_max_dep,
// 				.jd_max_arr = calc_data.jd_max_arr,
// 				.max_duration = calc_data.max_duration,
// 				.step_dep_date = calc_data.step_dep_date,
// 				.num_deps_per_date = calc_data.num_deps_per_date,
// 				.max_num_waiting_orbits = calc_data.max_num_waiting_orbits,
// 				.dv_filter = calc_data.dv_filter,
// 				.calc_acc = calc_data.calc_acc
// 		};
//
// 			fwrite(&bin_header.v4, sizeof(struct ItinStepBinHeaderV4), 1, file);
// 			break;
// 		default: bin_header.is_valid.ptr = NULL;
// 	}
// }
//
// ItinStepFileHeaderData get_itins_bfile_header(FILE *file, int header_version) {
// 	int file_type;
// 	union ItinStepBinHeader bin_header;
// 	fread(&file_type, sizeof(int), 1, file);
// 	ItinStepBinHeaderData header_data = {.file_type = file_type, .num_deps = -1, .calc_data.seq_info.to_target.type = -1};
//
// 	bin_types = get_itins_file_bin_types_from_file_type(file_type);
//
// 	int buf;
// 	switch(bin_types.header_version) {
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
// 				header_data.system = load_celestial_system_from_bfile(file, bin_types);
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
// 				header_data.system = load_celestial_system_from_bfile(file, bin_types);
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
// 			header_data.system = load_celestial_system_from_bfile(file, bin_types);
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

// void print_header_data_to_string(ItinStepBinHeaderData header, char *string, enum DateType date_format) {
// 	sprintf(string, "Number of stored nodes: %d\n", header.num_nodes);
// 	sprintf(string, "%sNumber of Departures: %d\n", string, header.num_deps);
// 	if(header.file_type > 2) {
// 		sprintf(string, "%sNumber of Itineraries: %d\n", string, header.num_itins);
// 		char date_string[32];
// 		date_to_string(convert_JD_date(header.calc_data.jd_min_dep, date_format), date_string, 1);
// 		sprintf(string, "%sMin departure date: %s\n", string, date_string);
// 		date_to_string(convert_JD_date(header.calc_data.jd_max_dep, date_format), date_string, 1);
// 		sprintf(string, "%sMax departure date: %s\n", string, date_string);
// 		date_to_string(convert_JD_date(header.calc_data.jd_max_arr, date_format), date_string, 1);
// 		sprintf(string, "%sMax arrival date: %s\n", string, date_string);
// 		sprintf(string, "%sMax duration: %.2f days\n", string, header.calc_data.max_duration);
// 		sprintf(string, "%sDep date step: %.4f days\n", string, header.calc_data.step_dep_date);
// 		sprintf(string, "%sNum of deps per date: %d\n", string, header.calc_data.num_deps_per_date);
// 		sprintf(string, "%sMax num of waiting orbits: %d\n", string, header.calc_data.max_num_waiting_orbits);
// 		sprintf(string, "%sMax tot dv: %.0f m/s\n", string, header.calc_data.dv_filter.max_totdv);
// 		sprintf(string, "%sMax dep dv: %.0f m/s\n", string, header.calc_data.dv_filter.max_depdv);
// 		sprintf(string, "%sMax sat dv: %.0f m/s\n", string, header.calc_data.dv_filter.max_satdv);
// 		if(header.file_type >= 5) {
// 			sprintf(string, "%sLambert accuracy: %.2e s\n", string, header.calc_data.calc_acc.lambert);
// 			sprintf(string, "%sFly-by Pos accuracy: %.2e m\n", string, header.calc_data.calc_acc.fb_finder);
// 		} else {
// 			sprintf(string, "%sLambert accuracy: %.2e s\n", string, 1.0);
// 			sprintf(string, "%sFly-by Pos accuracy: %.2e m\n", string, 1.0);
// 		}
// 		sprintf(string, "%sDeparture Periapsis: %.0fkm\n", string, header.calc_data.dv_filter.dep_periapsis / 1e3);
// 		sprintf(string, "%sArrival Periapsis: %.0fkm\n", string, header.calc_data.dv_filter.arr_periapsis / 1e3);
// 		if(header.calc_data.dv_filter.last_transfer_type == TF_FLYBY)
// 			sprintf(string, "%sLast transfer type: Fly-By\n", string);
// 		if(header.calc_data.dv_filter.last_transfer_type == TF_CAPTURE)
// 			sprintf(string, "%sLast transfer type: Capture\n", string);
// 		if(header.calc_data.dv_filter.last_transfer_type == TF_CIRC)
// 			sprintf(string, "%sLast transfer type: Circularization\n", string);
//
// 		if(header.calc_data.seq_info.to_target.type == ITIN_SEQ_INFO_TO_TARGET) {
// 			sprintf(string, "%sDeparture body: %s\n", string, header.calc_data.seq_info.to_target.dep_body->name);
// 			sprintf(string, "%sArrival body: %s\n", string, header.calc_data.seq_info.to_target.arr_body->name);
// 			sprintf(string, "%sAllowed Fly-By bodies:\n", string);
// 			for(int i = 0; i < header.calc_data.seq_info.to_target.num_flyby_bodies; i++) sprintf(string, "%s  - %s\n", string, header.calc_data.seq_info.to_target.flyby_bodies[i]->name);
// 		} else if(header.calc_data.seq_info.spec_seq.type == ITIN_SEQ_INFO_SPEC_SEQ) {
// 			sprintf(string, "%sSequence:\n", string);
// 			for(int i = 0; i < header.calc_data.seq_info.spec_seq.num_steps; i++) sprintf(string, "%s  %d. %s\n", string, i+1, header.calc_data.seq_info.spec_seq.bodies[i]->name);
// 		}
// 	} else {
// 		sprintf(string, "%s\nCan't find further analysis parameters because the analysis file\nwas created in version 1.2.2 or before\n", string);
// 	}
// }
