#include "settings.h"
#include "orbitlib.h"
#include "gui_manager.h"


GObject *cb_settings_datetime_type;


struct GlobalSettings {
	DateSystem date_system;
} global_settings = {DATE_ISO};


void init_global_settings(GtkBuilder *builder) {
	cb_settings_datetime_type = gtk_builder_get_object(builder, "cb_settings_datetime_type");
}

G_MODULE_EXPORT void on_change_datetime_type() {
	DateSystem old_date_system = global_settings.date_system;
	switch (gtk_combo_box_get_active(GTK_COMBO_BOX(cb_settings_datetime_type))) {
		case 1:
			global_settings.date_system.date_type = DATE_CUSTOM;
			global_settings.date_system.days_per_year = 426;
			global_settings.date_system.hours_per_day = 6;
			break;
		case 2:
			global_settings.date_system.date_type = DATE_CUSTOM;
			global_settings.date_system.days_per_year = 365;
			global_settings.date_system.hours_per_day = 24;
			break;
		default:
			global_settings.date_system.date_type = DATE_ISO;
	}
	change_gui_date_system(old_date_system, global_settings.date_system);
}

DateSystem get_settings_datetime_system() {
	return global_settings.date_system;
}