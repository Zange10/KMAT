#include "dynamics.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "post_sim_prop.h"

SystemPropagation init_system_propagation(CelestSystem *system, SystemPropagation *cb_sysprop) {
	int num_bodies = system->num_bodies+1;
	Body **all_bodies = calloc(num_bodies, sizeof(Body*));
	all_bodies[0] = system->cb;
	memcpy(&all_bodies[1], system->bodies, system->num_bodies*sizeof(Body*));

	return (SystemPropagation) {
		.system = system,
		.num_bodies = num_bodies,
		.all_bodies = all_bodies,
		.t = data_array1_create(),
		.x = data_arrayn_create(num_bodies*6),
		.dxdt = data_arrayn_create(num_bodies*6),
		.cb_sysprop = cb_sysprop
	};
}

int get_cb_sysprop_body_idx(SystemPropagation *sysprop, Body *body) {
	for(int i = 0; i < sysprop->num_bodies; i++) {
		if(sysprop->all_bodies[i] == body) return i;
	}
	return -1;
}

void free_system_propagation(SystemPropagation sysprop) {
	if(sysprop.t) data_array1_free(sysprop.t);
	if(sysprop.x) data_arrayn_free(sysprop.x);
	if(sysprop.dxdt) data_arrayn_free(sysprop.dxdt);
	if(sysprop.all_bodies) free(sysprop.all_bodies);
}


Vector3 calc_j2_acc(Vector3 r, Vector3 r_norm, Body *body) {
	double r_mag_sq = sq_mag_vec3(r);
	Vector3 n = body->north_vec;
	double s = dot_vec3(r_norm, n);
	double a = 3*body->mu*body->j2*body->radius*body->radius / (2*r_mag_sq*r_mag_sq);
	Vector3 b = scale_vec3(r_norm, 5*s*s-1);
	Vector3 c = scale_vec3(n, -2*s);
	return scale_vec3(add_vec3(b,c), a);
}

Vector3 calc_j4_acc(Vector3 r, Vector3 r_norm, Body *body) {
	double r_mag_sq = sq_mag_vec3(r);
	Vector3 n = body->north_vec;

	double s = dot_vec3(r_norm, n);
	double s2 = s * s;
	double s3 = s2 * s;
	double s4 = s2 * s2;

	double a = 5 * body->mu * body->j4
			 * pow(body->radius, 4)
			 / (8 * r_mag_sq * r_mag_sq * r_mag_sq);

	Vector3 b = scale_vec3(r_norm, 3 - 42*s2 + 63*s4);
	Vector3 c = scale_vec3(n, 12*s - 28*s3);

	return scale_vec3(add_vec3(b, c), a);
}

void get_system_barycenter_params(CelestSystem *system, OSV *osv_list, Vector3 *r, Vector3 *v);

void update_acceleration(Vector3 r_i, Vector3 r_j, Body *body_i, Body *body_j, Vector3 *acc_i, Vector3 *acc_j) {
	Vector3 r_ij = subtract_vec3(r_j, r_i);
	double sq_r_ij_mag = sq_mag_vec3(r_ij);
	Vector3 r_ij_norm = norm_vec3(r_ij);

	if(acc_i && body_j && body_j->mu > 0) {
		Vector3 acc_ij = scale_vec3(r_ij_norm, body_j->mu/sq_r_ij_mag);
		if(body_j->j2 != 0) {
			Vector3 acc_ij_j2 = calc_j2_acc(scale_vec3(r_ij,-1), scale_vec3(r_ij_norm,-1), body_j);
			acc_ij = add_vec3(acc_ij, acc_ij_j2);
		}
		if(body_j->j4 != 0) {
			Vector3 acc_ij_j4 = calc_j4_acc(scale_vec3(r_ij,-1), scale_vec3(r_ij_norm,-1), body_j);
			acc_ij = add_vec3(acc_ij, acc_ij_j4);
		}
		*acc_i = add_vec3(*acc_i, acc_ij);
	}

	if(acc_j && body_i && body_i->mu > 0) {
		Vector3 acc_ji = scale_vec3(r_ij_norm, -body_i->mu/sq_r_ij_mag);
		if(body_i->j2 != 0) {
			Vector3 acc_ji_j2 = calc_j2_acc(r_ij, r_ij_norm, body_i);
			acc_ji = add_vec3(acc_ji, acc_ji_j2);
		}
		if(body_i->j4 != 0) {
			Vector3 acc_ji_j4 = calc_j4_acc(r_ij, r_ij_norm, body_i);
			acc_ji = add_vec3(acc_ji, acc_ji_j4);
		}
		*acc_j = add_vec3(*acc_j, acc_ji);
	}
}

void model_dxdt(double t, double *x, double *dxdt, size_t num_states, void *params) {
	ModelParams *p = params;
	SystemPropagation *sysprop = p->sysprop;
	Vector3 *r = (Vector3 *) x;
	Vector3 *v = (Vector3 *) &x[sysprop->num_bodies*3];
	Vector3 *drdt = (Vector3*) dxdt;
	Vector3 *dvdt = (Vector3*) &dxdt[sysprop->num_bodies*3];
	memcpy(drdt, v, sysprop->num_bodies*sizeof(Vector3));
	memset(dvdt, 0, sysprop->num_bodies*sizeof(Vector3));

	for(int i = 0; i < sysprop->num_bodies; i++) {
		for(int j = i+1; j < sysprop->num_bodies; j++) {
			update_acceleration(r[i], r[j], sysprop->all_bodies[i], sysprop->all_bodies[j], &dvdt[i], &dvdt[j]);
		}
	}

	if(sysprop->cb_sysprop) {
		SystemPropagation *cb_sysprop = sysprop->cb_sysprop;
		int body_idx = get_cb_sysprop_body_idx(cb_sysprop, sysprop->all_bodies[0]);
		Vector3 *cbs_pos = calloc(cb_sysprop->num_bodies, sizeof(Vector3));
		Vector3 *cbs_vel = calloc(cb_sysprop->num_bodies, sizeof(Vector3));
		state_at_time3(cbs_pos, cbs_vel, t, cb_sysprop->t, cb_sysprop->x, cb_sysprop->dxdt, cb_sysprop->num_bodies);

		Vector3 r_bc, v_bc, r_cb;
		OSV *osv_list = malloc(sysprop->num_bodies*sizeof(OSV));
		for(int i = 0; i < sysprop->num_bodies; i++) {
			osv_list[i] = (OSV) {
				*((Vector3*) &x[i*3]),
				*((Vector3*) &x[sysprop->num_bodies*3 + i*3])
			};
		}
		get_system_barycenter_params(sysprop->system, osv_list, &r_bc, &v_bc);
		r_cb = subtract_vec3(cbs_pos[body_idx], r_bc);
		for(int i = 0; i < cb_sysprop->num_bodies; i++) {
			if(i == body_idx) continue;
			for(int j = 0; j < sysprop->num_bodies; j++) {
				Vector3 r_j = add_vec3(r_cb, *((Vector3*) &x[j*3]));
				update_acceleration(cbs_pos[i], r_j, cb_sysprop->all_bodies[i], NULL, NULL, &dvdt[j]);
			}
		}
		free(cbs_pos); free(cbs_vel);
	}
}

double model_error_acc(double *dp, double *dq, size_t num_states, void *params) {
	ModelParams *p = params;
	SystemPropagation *sysprop = p->sysprop;
	Vector3 *rp = (Vector3 *) dp;
	Vector3 *vp = (Vector3 *) &dp[sysprop->num_bodies*3];
	Vector3 *rq = (Vector3 *) dq;
	Vector3 *vq = (Vector3 *) &dq[sysprop->num_bodies*3];

	double max_sq_error = 0;

	for(int i = 0; i < sysprop->num_bodies; i++) {
		double dr = sq_mag_vec3(subtract_vec3(rp[i], rq[i]));
		double dv = sq_mag_vec3(subtract_vec3(vp[i], vq[i]));

		double sq_err = dr/(p->r_acc*p->r_acc) + dv/(p->v_acc*p->v_acc);
		if(sq_err > max_sq_error) max_sq_error = sq_err;
	}

	return sqrt(max_sq_error);
}

void create_state_space(Body **all_bodies, int num_bodies, int ephem_idx, double *x) {
	for(int i = 0; i < num_bodies; i++) {
		Vector3 *r = (Vector3*) &x[i*3];
		Vector3 *v = (Vector3*) &x[num_bodies*3 + i*3];
		Ephem ephem;
		if(all_bodies[i]->ephem) {
			ephem = all_bodies[i]->ephem[ephem_idx];
			*r = ephem.r;
			*v = ephem.v;
			Body *cb = all_bodies[i]->orbit.cb;
			while(cb->ephem) {
				*r = add_vec3(*r, cb->ephem[ephem_idx].r);
				*v = add_vec3(*v, cb->ephem[ephem_idx].v);
				cb = cb->orbit.cb;
			}
		} else {
			*r = vec3(0,0,0);
			*v = vec3(0,0,0);
		}
	}
}

void get_system_barycenter_params(CelestSystem *system, OSV *osv_list, Vector3 *r, Vector3 *v) {
	*r = vec3(0,0,0);
	*v = vec3(0,0,0);
	double mu = system->cb->mu;

	for(int i = 0; i < system->num_bodies; i++) {
		double mu_i = system->bodies[i]->mu;
		mu += mu_i;
		*r = add_vec3(*r, scale_vec3(osv_list[i+1].r, mu_i));
		*v = add_vec3(*v, scale_vec3(osv_list[i+1].v, mu_i));
	}

	*r = add_vec3(scale_vec3(*r, 1.0 / mu), osv_list[0].r);
	*v = add_vec3(scale_vec3(*v, 1.0 / mu), osv_list[0].v);
}

void get_system_barycenter_params_from_ephems(CelestSystem *system, int ephem_idx, Vector3 *r, Vector3 *v) {
	OSV *osv = calloc(system->num_bodies+1, sizeof(OSV));
	osv[0] = (OSV) {system->cb->ephem[ephem_idx].r, system->cb->ephem[ephem_idx].v};
	for(int i = 0; i < system->num_bodies; i++)
		osv[i+1] = (OSV) {system->bodies[i]->ephem[ephem_idx].r, system->bodies[i]->ephem[ephem_idx].v};

	get_system_barycenter_params(system, osv, r, v);
}

void create_state_space_from_system(CelestSystem *system, int ephem_idx, double *x) {
	for(int i = 0; i <= system->num_bodies; i++) {
		Vector3 *r = (Vector3*) &x[i*3];
		Vector3 *v = (Vector3*) &x[(system->num_bodies+1)*3 + i*3];
		if(i > 0) {
			Body *body = system->bodies[i-1];
			if(body->system) {
				get_system_barycenter_params_from_ephems(body->system, ephem_idx, r, v);
			} else {
				Ephem ephem = body->ephem[ephem_idx];
				*r = ephem.r;
				*v = ephem.v;
			}
		} else {
			*r = vec3(0,0,0);
			*v = vec3(0,0,0);
		}
	}
}

void reset_state_to_cb_in_origin(double *x, int num_bodies) {
	Vector3 r0 = *((Vector3*) x);
	Vector3 v0 = *((Vector3*) &x[3*num_bodies]);
	for(int i = 0; i < num_bodies; i++) {
		Vector3 *r = (Vector3*) &x[i*3];
		Vector3 *v = (Vector3*) &x[num_bodies*3 + i*3];
		*r = subtract_vec3(*r, r0);
		*v = subtract_vec3(*v, v0);
	}
}

void reset_system_propagation_states_to_cb_in_origin(SystemPropagation *sysprop) {
	for(int i = 0; i < data_arrayn_size(sysprop->x); i++) {
		reset_state_to_cb_in_origin(data_arrayn_get(sysprop->x, i), sysprop->num_bodies);
		reset_state_to_cb_in_origin(data_arrayn_get(sysprop->dxdt, i), sysprop->num_bodies);
	}
}

void run_system_propagation(SystemPropagation *sysprop, double jd0, double dt, double r_acc, double v_acc, DateSystem date_system, DataArray2 **ephem_err) {
	ModelParams params = {
		.sysprop = sysprop,
		.r_acc = r_acc,
		.v_acc = v_acc
	};

	ODEParams ode = {
		.params = (void*) &params,
		.dxdt_func = &model_dxdt,
		.num_states = sysprop->num_bodies*6,
		.acc_func = &model_error_acc
	};

	double sim_time = 0;
	double t = 0;
	double jd1 = jd0 + dt/secs_per_day(date_system);
	Body *eph_body = sysprop->all_bodies[1];

	int ephem_idx = get_ephem_idx_from_jd(eph_body->ephem, eph_body->num_ephems, jd0);
	double *x = calloc(sysprop->num_bodies*6, sizeof(double));
	double *last_x = calloc(sysprop->num_bodies*6, sizeof(double));

	while(eph_body->ephem[ephem_idx].epoch < jd1) {
		printf("%d\n", ephem_idx);
		double dt_in_days = eph_body->ephem[ephem_idx+1].epoch-eph_body->ephem[ephem_idx].epoch;
		double total_prop_time = dt_in_days*secs_per_day(date_system);


		create_state_space_from_system(sysprop->system, ephem_idx, x);
		if(ephem_err && t != 0) {
			for(int i = 0; i < sysprop->num_bodies; i++) {
				Vector3 r = *((Vector3*) &x[i*3]);
				Vector3 v = *((Vector3*) &x[sysprop->num_bodies*3+i*3]);
				Vector3 last_r = *((Vector3*) &last_x[i*3]);
				Vector3 last_v = *((Vector3*) &last_x[sysprop->num_bodies*3+i*3]);
				double r_err = mag_vec3(subtract_vec3(r, last_r));
				double v_err = mag_vec3(subtract_vec3(v, last_v));
				data_array2_append_new(ephem_err[i], vec2(ephem_idx, r_err));
				data_array2_append_new(ephem_err[sysprop->num_bodies+i], vec2(ephem_idx, v_err));
				printf("%s:  %fkm  |  %fm/s\n", sysprop->all_bodies[i]->name, r_err/1e3, v_err);
			}
		}


		ODEResult res = run_dopri87_prop(x, t, ode, total_prop_time, 0, true, true);
		reset_state_to_cb_in_origin(x, sysprop->num_bodies);
		data_array1_append_array(sysprop->t, res.t, true);
		data_arrayn_append_array(sysprop->x, res.x, true);
		data_arrayn_append_array(sysprop->dxdt, res.dxdt, true);
		res.t = NULL;
		res.x = NULL;
		res.dxdt = NULL;
		free_ode_result(res);
		sim_time += res.calc_time;
		t+=total_prop_time;
		ephem_idx++;
		memcpy(last_x, x, sizeof(double)*sysprop->num_bodies*6);
	}
	reset_system_propagation_states_to_cb_in_origin(sysprop);
	free(x);
	free(last_x);

	printf("sim_time: %fs\n", sim_time);
}
