#include "file_io_itinstep.h"

#include "file_io_readwrite.h"


bool store_steps_in_bfile(FILE *file, struct ItinStep *step, CelestSystem *system, int step_version) {
	if(step_version == 3) {
		write_vec3(file, step->r);
		write_vec3(file, step->v_dep);
		write_vec3(file, step->v_arr);
		write_vec3(file, step->v_body);
		write_dbl(file, step->t);
		write_i32(file, get_body_system_id(step->body, system));
		write_u16(file, step->params);
		write_i32(file, step->num_next_nodes);

		for(int i = 0; i < step->num_next_nodes; i++) {
			store_steps_in_bfile(file, step->next[i], system, step_version);
		}
	} else {
		return false;
	}
	return true;
}


void load_step_from_bfile_old(struct ItinStep *step, FILE *file, CelestSystem *system, int step_type);

struct ItinStep * load_steps_from_bfile(FILE *file, CelestSystem *system, int step_version) {
	struct ItinStep *step = NULL;
	if(step_version == 0 || step_version == 2) {
		step = malloc(sizeof(struct ItinStep));
		load_step_from_bfile_old(step, file, system, step_version);
	} else if(step_version == 3) {
		step = malloc(sizeof(struct ItinStep));
		step->next = NULL;
		step->prev = NULL;
		int body_id, params;
		read_vec3(file, &step->r);
		read_vec3(file, &step->v_dep);
		read_vec3(file, &step->v_arr);
		read_vec3(file, &step->v_body);
		read_dbl(file, &step->t);
		read_i32(file, &body_id);
		read_u16(file, &params);
		read_i32(file, &step->num_next_nodes);

		if(body_id >= 0) step->body = system->bodies[body_id];
		step->params = (uint16_t) params;
		if(step->num_next_nodes > 1e6) step->num_next_nodes = 0;	// stop possible overflows
		if(step->num_next_nodes > 0) step->next = malloc(step->num_next_nodes*sizeof(struct ItinStep*));

		for(int i = 0; i < step->num_next_nodes; i++) {
			step->next[i] = load_steps_from_bfile(file, system, step_version);
			step->next[i]->prev = step;
		}
	}
	return step;
}




union ItinStepBin {
	struct ItinStepBinValid {
		int *ptr;
	} is_valid;

	struct ItinStepBinT0 {
		Vector3 r;
		Vector3 v_dep, v_arr, v_body;
		double date;
		int num_next_nodes;
	} t0;

	struct ItinStepBinT2 {
		double date;
		Vector3 r;
		Vector3 v_dep, v_arr, v_body;
		int body_id;
		int num_next_nodes;
	} t2;
};

void convert_bin_ItinStep(union ItinStepBin bin_step, struct ItinStep *step, CelestSystem *system, int step_type) {
	switch(step_type) {
		case 0:	step->body = NULL;
			step->r = bin_step.t0.r;
			step->v_arr = bin_step.t0.v_arr;
			step->v_body = bin_step.t0.v_body;
			step->v_dep = bin_step.t0.v_dep;
			step->t = (bin_step.t0.date-system->ut0)*86400;
			step->num_next_nodes = bin_step.t0.num_next_nodes;
			step->params = 1;
			step->prev = NULL;
			break;
		case 2:	step->body = system->bodies[bin_step.t2.body_id];
			step->r = bin_step.t2.r;
			step->v_arr = bin_step.t2.v_arr;
			step->v_body = bin_step.t2.v_body;
			step->v_dep = bin_step.t2.v_dep;
			step->t = (bin_step.t2.date-system->ut0)*86400;
			step->num_next_nodes = bin_step.t2.num_next_nodes;
			step->params = 1;
			step->prev = NULL;
			break;
		default: break;
	}
}

void load_step_from_bfile_old(struct ItinStep *step, FILE *file, CelestSystem *system, int step_type) {
	union ItinStepBin bin_step;

	switch(step_type) {
		case 0:	fread(&bin_step.t0, sizeof(struct ItinStepBinT0), 1, file);
			convert_bin_ItinStep(bin_step, step, system, step_type);
			break;
		case 2:	fread(&bin_step.t2, sizeof(struct ItinStepBinT2), 1, file);
			convert_bin_ItinStep(bin_step, step, system, step_type);
			break;
		default: break;
	}

	if(step->num_next_nodes > 1e6) return;	// avoid overflows

	if(step->num_next_nodes > 0)
		step->next = (struct ItinStep **) malloc(step->num_next_nodes * sizeof(struct ItinStep *));
	else step->next = NULL;

	for(int i = 0; i < step->num_next_nodes; i++) {
		step->next[i] = (struct ItinStep *) malloc(sizeof(struct ItinStep));
		load_step_from_bfile_old(step->next[i], file, system, step_type);
		step->next[i]->prev = step;
	}
}