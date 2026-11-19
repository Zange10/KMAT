#ifndef KSP_SETTINGS_H
#define KSP_SETTINGS_H

#include <gtk/gtk.h>
#include "orbitlib_datetime.h"

void init_global_settings(GtkBuilder *builder);
DateSystem get_settings_datetime_system();


// Handler --------------------------
G_MODULE_EXPORT void on_change_datetime_type();

#endif //KSP_SETTINGS_H
