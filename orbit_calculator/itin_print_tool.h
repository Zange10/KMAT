#ifndef KMAT_ITIN_PRINT_TOOL_H
#define KMAT_ITIN_PRINT_TOOL_H

#include "itin_tool.h"


// store itineraries in text file from multiple departures (pre-order storing)
// void store_itineraries_in_file(struct ItinStep **departures, int num_nodes, int num_deps);

void itinerary_short_overview_to_string(struct ItinStep *step, CelestSystem *system, DateSystem date_system, double dep_periapsis, double arr_periapsis, char *string);

void itinerary_detailed_overview_to_string(struct ItinStep *step, CelestSystem *system, DateSystem date_system, double dep_periapsis, double arr_periapsis, char *string);

void itinerary_step_parameters_to_string(char *s_label, char *s_values, DateSystem date_system, double dep_periapsis, double arr_periapsis, struct ItinStep *step);

// print itinerary dates (arrival first)
void print_itinerary(struct ItinStep *itin, CelestSystem *system, DateSystem date_system);

#endif //KMAT_ITIN_PRINT_TOOL_H
