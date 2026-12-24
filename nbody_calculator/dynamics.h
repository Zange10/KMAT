#ifndef KMAT_DYNAMICS_H
#define KMAT_DYNAMICS_H

#include "numericslib.h"
#include "orbitlib_celestial.h"

typedef struct {
	int num_bodies;
	Body **all_bodies;
	DataArray1 *t;
	DataArrayN *x;
	DataArrayN *dxdt;
	CelestSystem *system;
} SystemPropagation;

typedef struct {
	int num_bodies;
	Body **all_bodies;
	double r_acc, v_acc;
} ModelParams;

SystemPropagation init_system_propagation(CelestSystem *system);
void free_system_propagation(SystemPropagation sysprop);
void model_dxdt(double *x, double *dxdt, size_t num_states, void *params);
double model_error_acc(double *dp, double *dq, size_t num_states, void *params);
void create_state_space_from_system(CelestSystem *system, int ephem_idx, double *x);
void run_system_propagation(SystemPropagation sysprop, double jd0, double dt, double r_acc, double v_acc, DateSystem date_system, DataArray2 **ephem_err);
void reset_state_to_cb_in_origin(double *x, int num_bodies);

#endif //KMAT_DYNAMICS_H