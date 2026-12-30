#ifndef STUDENT_MGMT_UI_H
#define STUDENT_MGMT_UI_H

#include <gtk/gtk.h>

/**
 * Starts the GTK3 main application window for the Student Management System.
 * data_path specifies the path to the persistent binary data file (defaults to
 * STORAGE_DEFAULT_FILE if NULL or empty).
 */
void ui_activate_app(GtkApplication *app, const char *data_path);

#endif /* STUDENT_MGMT_UI_H */
