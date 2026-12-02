#include "settings.h"
#include "orbitlib.h"
#include "gui_manager.h"


GObject *cb_settings_datetime_type;
GObject *grid_settings_custom_date;
GObject *sb_settings_custom_date_dpy;
GObject *sb_settings_custom_date_hpd;
GObject *bt_settings_use_custom;


struct GlobalSettings {
	DateSystem date_system;
	DateSystem custom_date_system;
} global_settings;


void update_custom_date_fields();

void init_global_settings(GtkBuilder *builder) {
	cb_settings_datetime_type = gtk_builder_get_object(builder, "cb_settings_datetime_type");
	grid_settings_custom_date = gtk_builder_get_object(builder, "grid_settings_custom_date");
	sb_settings_custom_date_dpy = gtk_builder_get_object(builder, "sb_settings_custom_date_dpy");
	sb_settings_custom_date_hpd = gtk_builder_get_object(builder, "sb_settings_custom_date_hpd");
	bt_settings_use_custom = gtk_builder_get_object(builder, "bt_settings_use_custom");

	global_settings.date_system = (DateSystem) {DATE_ISO};
	global_settings.custom_date_system = (DateSystem) {DATE_CUSTOM, 365, 24};

	update_custom_date_fields();
}

void update_custom_date_fields() {
	if(gtk_combo_box_get_active(GTK_COMBO_BOX(cb_settings_datetime_type)) == 4)
		gtk_widget_set_sensitive(GTK_WIDGET(grid_settings_custom_date), TRUE);
	else
		gtk_widget_set_sensitive(GTK_WIDGET(grid_settings_custom_date), FALSE);

	if(global_settings.date_system.date_type == DATE_ISO || global_settings.date_system.date_type == DATE_ORD) {
		gtk_spin_button_set_digits(GTK_SPIN_BUTTON(sb_settings_custom_date_dpy), 2);
		gtk_spin_button_set_value(GTK_SPIN_BUTTON(sb_settings_custom_date_dpy), 365.25);
		gtk_spin_button_set_value(GTK_SPIN_BUTTON(sb_settings_custom_date_hpd), 24);
	} else {
		gtk_spin_button_set_digits(GTK_SPIN_BUTTON(sb_settings_custom_date_dpy), 0);
		gtk_spin_button_set_value(GTK_SPIN_BUTTON(sb_settings_custom_date_dpy), global_settings.date_system.days_per_year);
		gtk_spin_button_set_value(GTK_SPIN_BUTTON(sb_settings_custom_date_hpd), global_settings.date_system.hours_per_day);
	}
}

G_MODULE_EXPORT void on_change_datetime_type() {
	DateSystem old_date_system = global_settings.date_system;

	switch (gtk_combo_box_get_active(GTK_COMBO_BOX(cb_settings_datetime_type))) {
		case 1:
			global_settings.date_system.date_type = DATE_ORD;
			break;
		case 2:
			global_settings.date_system.date_type = DATE_CUSTOM;
			global_settings.date_system.days_per_year = 426;
			global_settings.date_system.hours_per_day = 6;
			break;
		case 3:
			global_settings.date_system.date_type = DATE_CUSTOM;
			global_settings.date_system.days_per_year = 365;
			global_settings.date_system.hours_per_day = 24;
			break;
		case 4:
			global_settings.date_system.date_type = DATE_CUSTOM;
			global_settings.date_system = global_settings.custom_date_system;
			break;
		default:
			global_settings.date_system.date_type = DATE_ISO;
	}

	update_custom_date_fields();
	change_gui_date_system(old_date_system, global_settings.date_system);
}

G_MODULE_EXPORT void on_settings_use_custom() {
	DateSystem old_date_system = global_settings.date_system;
	global_settings.custom_date_system.hours_per_day = (int) gtk_spin_button_get_value(GTK_SPIN_BUTTON(sb_settings_custom_date_hpd));
	global_settings.custom_date_system.days_per_year = (int) gtk_spin_button_get_value(GTK_SPIN_BUTTON(sb_settings_custom_date_dpy));
	global_settings.date_system = global_settings.custom_date_system;
	change_gui_date_system(old_date_system, global_settings.date_system);
}

DateSystem get_settings_datetime_system() {
	return global_settings.date_system;
}