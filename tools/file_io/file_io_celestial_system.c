#include "file_io_celestial_system.h"

#include "file_io_readwrite.h"


bool store_body_in_bfile(FILE *file, CelestSystem *system, Body *body, int body_version) {
	if(body_version == 5) {
		write_str(file, body->name, sizeof(body->name));
		write_dbl(file, body->color[0]);
		write_dbl(file, body->color[1]);
		write_dbl(file, body->color[2]);
		write_i32(file, body->id);
		write_dbl(file, body->mu);
		write_dbl(file, body->radius);
		write_dbl(file, body->rotation_period);
		write_dbl(file, body->sl_atmo_p);
		write_dbl(file, body->scale_height);
		write_dbl(file, body->atmo_alt);
		write_dbl(file, body->north_pole_ra);
		write_dbl(file, body->north_pole_decl);
		write_dbl(file, body->rot_ut0);
		if(body != system->cb) {
			write_dbl(file, body->orbit.a);
			write_dbl(file, body->orbit.e);
			write_dbl(file, body->orbit.i);
			write_dbl(file, body->orbit.raan);
			write_dbl(file, body->orbit.arg_peri);
			write_dbl(file, body->orbit.ta);
		}
	} else {
		return false;
	}
	return true;
}

bool store_celestial_system_in_bfile(FILE *file, CelestSystem *system, int system_version, int body_version) {
	if(system_version == 3) {
		write_str(file, system->name, sizeof(system->name));
		write_u32(file, system->num_bodies);
		write_u8(file, system->prop_method);
		write_dbl(file, system->ut0);
		write_i32(file, get_body_system_id(system->home_body, system));
		store_body_in_bfile(file, system, system->cb, body_version);

		for(int i = 0; i < system->num_bodies; i++) {
			store_body_in_bfile(file, system, system->bodies[i], body_version);
		}
		write_i32(file, -1);
	} else {
		return false;
	}
	return true;
}


Body * load_body_from_bfile(FILE *file, CelestSystem *system, int body_version) {
	Body *body = new_body();
	if(body_version == 5) {
		read_str(file, body->name, sizeof(body->name));
		read_dbl(file, &body->color[0]);
		read_dbl(file, &body->color[1]);
		read_dbl(file, &body->color[2]);
		read_i32(file, &body->id);
		read_dbl(file, &body->mu);
		read_dbl(file, &body->radius);
		read_dbl(file, &body->rotation_period);
		read_dbl(file, &body->sl_atmo_p);
		read_dbl(file, &body->scale_height);
		read_dbl(file, &body->atmo_alt);
		read_dbl(file, &body->north_pole_ra);
		read_dbl(file, &body->north_pole_decl);
		read_dbl(file, &body->rot_ut0);
		if(system->cb == NULL) {
			body->system = system;
			system->cb = body;
		} else {
			body->orbit.cb = system->cb;
			read_dbl(file, &body->orbit.a);
			read_dbl(file, &body->orbit.e);
			read_dbl(file, &body->orbit.i);
			read_dbl(file, &body->orbit.raan);
			read_dbl(file, &body->orbit.arg_peri);
			read_dbl(file, &body->orbit.ta);
		}
	} else {
		return NULL;
	}
	return body;
}



CelestSystem * load_celestial_system_from_bfile_old(FILE *file, int system_version, int body_version);

CelestSystem * load_celestial_system_from_bfile(FILE *file, int system_version, int body_version) {
	CelestSystem *system = new_system();

	if(system_version == 2) {
		system = load_celestial_system_from_bfile_old(file, system_version, body_version);
	} else if(system_version == 3) {
		int prop_method, home_body_id, end_of_system_designator;
		read_str(file, system->name, sizeof(system->name));
		read_u32(file, &system->num_bodies);
		read_u8(file, &prop_method);
		system->prop_method = prop_method;
		read_dbl(file, &system->ut0);
		read_i32(file, &home_body_id);
		system->cb = load_body_from_bfile(file, system, body_version);

		system->bodies = malloc(system->num_bodies * sizeof(Body *));
		for(int i = 0; i < system->num_bodies; i++)
			system->bodies[i] = load_body_from_bfile(file, system, body_version);
		if(home_body_id >= 0 && home_body_id < system->num_bodies)
			system->home_body = system->bodies[home_body_id];

		read_i32(file, &end_of_system_designator);
		if(end_of_system_designator != -1) {
			free_celestial_system(system);
			return NULL;
		}
	} else {
		free_celestial_system(system);
		return NULL;
	}

	if(system->prop_method == EPHEMS) {
		for(int i = 0; i < system->num_bodies; i++) {
			get_body_ephems(system->bodies[i], (Datetime){1950, 1, 1},(Datetime){2100, 1, 1}, (Datetime){0,1}, "../Ephemerides");
		}
	}
	return system;
}






// OLD STUFF ------------------------------------------

union CelestialSystemBin {
	struct CelestialSystemBinValid {
		int *ptr;
	} is_valid;

	struct CelestialSystemBinV2 {
		char name[50];
		int num_bodies;
		enum CelestSystemPropMethod calc_method;
		double ut0;
	} v2;
};

union CelestialBodyBin {
	struct CelestialBodyBinValid {
		int *ptr;
	} is_valid;

	struct CelestialBodyBinV2 {
		char name[32];
		double color[3];
		int id;  // ID given by JPL's Horizon API
		double mu;
		double radius;
		double atmo_alt;
		double a, e, incl, raan, arg_peri, theta;
	} v2;

	struct CelestialBodyBinV3 {
		char name[32];
		bool is_home_body;
		double color[3];
		int id;  // ID given by JPL's Horizon API
		double mu;
		double radius;
		double atmo_alt;
		double north_pole_ra, north_pole_decl, rot_ut0;
		double a, e, incl, raan, arg_peri, theta;
	} v3;

	struct CelestialBodyBinV4 {
		char name[32];
		bool is_home_body;
		double color[3];
		int id;  // ID given by JPL's Horizon API
		double mu;
		double radius;
		double atmo_alt;
		double scale_height;
		double north_pole_ra, north_pole_decl, rot_ut0;
		double a, e, incl, raan, arg_peri, theta;
	} v4;
};

CelestSystem * convert_bin_celestial_system(union CelestialSystemBin bin_system, int system_bin_version) {
	CelestSystem *system = new_system();
	if(system_bin_version == 2) {
		sprintf(system->name, "%s", bin_system.v2.name);
		system->num_bodies = bin_system.v2.num_bodies;
		if(system->num_bodies > 1e3) { free(system); return NULL; }    // avoid overflows
		system->prop_method = bin_system.v2.calc_method;
		system->ut0 = bin_system.v2.ut0;
	}
	system->bodies = (Body **) malloc(system->num_bodies*sizeof(Body *));
	return system;
}

Body * convert_bin_celestial_body(union CelestialBodyBin bin_body, CelestSystem *system, int body_bin_version) {
	Body *body = new_body();
	if(body_bin_version == 2) {
		sprintf(body->name, "%s", bin_body.v2.name);
		body->color[0] = bin_body.v2.color[0];
		body->color[1] = bin_body.v2.color[1];
		body->color[2] = bin_body.v2.color[2];
		body->id = bin_body.v2.id;
		body->mu = bin_body.v2.mu;
		body->radius = bin_body.v2.radius;
		body->atmo_alt = bin_body.v2.atmo_alt;
		if(system->cb != NULL)
			body->orbit = constr_orbit_from_elements(
					bin_body.v2.a,
					bin_body.v2.e,
					bin_body.v2.incl,
					bin_body.v2.raan,
					bin_body.v2.arg_peri,
					bin_body.v2.theta,
					system->cb);
	} else if(body_bin_version == 3) {
		sprintf(body->name, "%s", bin_body.v3.name);
		body->color[0] = bin_body.v3.color[0];
		body->color[1] = bin_body.v3.color[1];
		body->color[2] = bin_body.v3.color[2];
		body->id = bin_body.v3.id;
		body->mu = bin_body.v3.mu;
		body->radius = bin_body.v3.radius;
		body->atmo_alt = bin_body.v3.atmo_alt;
		body->north_pole_ra = bin_body.v3.north_pole_ra;
		body->north_pole_decl = bin_body.v3.north_pole_decl;
		body->rot_ut0 = bin_body.v3.rot_ut0;
		if(bin_body.v3.is_home_body) system->home_body = body;
		if(system->cb != NULL)
			body->orbit = constr_orbit_from_elements(
					bin_body.v3.a,
					bin_body.v3.e,
					bin_body.v3.incl,
					bin_body.v3.raan,
					bin_body.v3.arg_peri,
					bin_body.v3.theta,
					system->cb);
	} else if(body_bin_version == 4) {
		sprintf(body->name, "%s", bin_body.v4.name);
		body->color[0] = bin_body.v4.color[0];
		body->color[1] = bin_body.v4.color[1];
		body->color[2] = bin_body.v4.color[2];
		body->id = bin_body.v4.id;
		body->mu = bin_body.v4.mu;
		body->radius = bin_body.v4.radius;
		body->atmo_alt = bin_body.v4.atmo_alt;
		body->scale_height = bin_body.v4.scale_height;
		body->north_pole_ra = bin_body.v4.north_pole_ra;
		body->north_pole_decl = bin_body.v4.north_pole_decl;
		body->rot_ut0 = bin_body.v4.rot_ut0;
		if(bin_body.v4.is_home_body) system->home_body = body;
		if(system->cb != NULL)
			body->orbit = constr_orbit_from_elements(
					bin_body.v4.a,
					bin_body.v4.e,
					bin_body.v4.incl,
					bin_body.v4.raan,
					bin_body.v4.arg_peri,
					bin_body.v4.theta,
					system->cb);
	}
	return body;
}

CelestSystem * load_celestial_system_from_bfile_old(FILE *file, int system_version, int body_version) {
	CelestSystem *system = 0;
	union CelestialSystemBin system_bin;
	switch(system_version) {
		case 2: fread(&system_bin.v2, sizeof(struct CelestialSystemBinV2), 1, file); break;
	}
	system = convert_bin_celestial_system(system_bin, system_version);
	if(system == NULL) return NULL;

	union CelestialBodyBin body_bin;
	switch(body_version) {
		case 2: fread(&body_bin.v2, sizeof(struct CelestialBodyBinV2), 1, file); break;
		case 3: fread(&body_bin.v3, sizeof(struct CelestialBodyBinV3), 1, file); break;
		case 4: fread(&body_bin.v4, sizeof(struct CelestialBodyBinV4), 1, file); break;
	}
	system->cb = convert_bin_celestial_body(body_bin, system, body_version);

	for(int i = 0; i < system->num_bodies; i++) {
		switch(body_version) {
			case 2: fread(&body_bin.v2, sizeof(struct CelestialBodyBinV2), 1, file); break;
			case 3: fread(&body_bin.v3, sizeof(struct CelestialBodyBinV3), 1, file); break;
			case 4: fread(&body_bin.v4, sizeof(struct CelestialBodyBinV4), 1, file); break;
		}
		system->bodies[i] = convert_bin_celestial_body(body_bin, system, body_version);
	}

	if(system->prop_method == EPHEMS) {
		for(int i = 0; i < system->num_bodies; i++) {
			get_body_ephems(system->bodies[i], (Datetime){1950, 1, 1},(Datetime){1950, 1, 1}, (Datetime){0,1}, "../Ephemerides");
		}
	}

	parse_and_sort_into_celestial_subsystems(system);

	return system;
}