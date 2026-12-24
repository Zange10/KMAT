#include "dynamics.h"

#include <math.h>
#include <string.h>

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

void update_acceleration(Vector3 r_i, Vector3 r_j, Body *body_i, Body *body_j, Vector3 *acc_i, Vector3 *acc_j) {
	Vector3 r_ij = subtract_vec3(r_j, r_i);
	double sq_r_ij_mag = sq_mag_vec3(r_ij);
	Vector3 r_ij_norm = norm_vec3(r_ij);

	Vector3 acc_ij = scale_vec3(r_ij_norm, body_j->mu/sq_r_ij_mag);
	Vector3 acc_ji = scale_vec3(r_ij_norm, -body_i->mu/sq_r_ij_mag);
	Vector3 acc_ij_j2 = calc_j2_acc(scale_vec3(r_ij,-1), scale_vec3(r_ij_norm,-1), body_j);
	Vector3 acc_ji_j2 = calc_j2_acc(r_ij, r_ij_norm, body_i);
	acc_ij = add_vec3(acc_ij, acc_ij_j2);
	acc_ji = add_vec3(acc_ji, acc_ji_j2);
	Vector3 acc_ij_j4 = calc_j4_acc(scale_vec3(r_ij,-1), scale_vec3(r_ij_norm,-1), body_j);
	Vector3 acc_ji_j4 = calc_j4_acc(r_ij, r_ij_norm, body_i);
	acc_ij = add_vec3(acc_ij, acc_ij_j4);
	acc_ji = add_vec3(acc_ji, acc_ji_j4);

	*acc_i = add_vec3(*acc_i, acc_ij);
	*acc_j = add_vec3(*acc_j, acc_ji);
}

void model_dxdt(double *x, double *dxdt, size_t num_states, void *params) {
	ModelParams *p = params;
	Vector3 *r = (Vector3 *) x;
	Vector3 *v = (Vector3 *) &x[p->num_bodies*3];
	Vector3 *drdt = (Vector3*) dxdt;
	Vector3 *dvdt = (Vector3*) &dxdt[p->num_bodies*3];
	memcpy(drdt, v, p->num_bodies*sizeof(Vector3));
	memset(dvdt, 0, p->num_bodies*sizeof(Vector3));

	for(int i = 0; i < p->num_bodies; i++) {
		for(int j = i+1; j < p->num_bodies; j++) {
			update_acceleration(r[i], r[j], p->all_bodies[i], p->all_bodies[j], &dvdt[i], &dvdt[j]);
		}
	}
}

double model_error_acc(double *dp, double *dq, size_t num_states, void *params) {
	ModelParams *p = params;
	Vector3 *rp = (Vector3 *) dp;
	Vector3 *vp = (Vector3 *) &dp[p->num_bodies*3];
	Vector3 *rq = (Vector3 *) dq;
	Vector3 *vq = (Vector3 *) &dq[p->num_bodies*3];

	double max_sq_error = 0;

	for(int i = 0; i < p->num_bodies; i++) {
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
	*r = scale_vec3(osv_list[0].r, system->cb->mu);
	*v = scale_vec3(osv_list[0].v, system->cb->mu);
	double mu = system->cb->mu;

	for(int i = 0; i < system->num_bodies; i++) {
		double mu_i = system->bodies[i]->mu;
		mu += mu_i;
		*r = add_vec3(*r, scale_vec3(add_vec3(osv_list[i+1].r, osv_list[0].r), mu_i));
		*v = add_vec3(*v, scale_vec3(add_vec3(osv_list[i+1].v, osv_list[0].v), mu_i));
	}

	*r = scale_vec3(*r, 1.0 / mu);
	*v = scale_vec3(*v, 1.0 / mu);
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
