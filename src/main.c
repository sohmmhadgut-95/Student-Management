#include "storage.h"
#include "ui.h"

#include <gtk/gtk.h>
#include <locale.h>
#include <stdlib.h>

static void on_activate(GtkApplication *app, gpointer user_data) {
    /* Ensure '.' decimal separator for GPA parsing regardless of user locale. */
    setlocale(LC_NUMERIC, "C");
    const char *data_path = (const char *)user_data;
    ui_activate_app(app, data_path);
}

int main(int argc, char **argv) {
    setlocale(LC_NUMERIC, "C");

    const char *env_path = getenv("STUDENT_MGMT_DATA_FILE");
    const char *data_path = (env_path && env_path[0] != '\0')
                                ? env_path
                                : STORAGE_DEFAULT_FILE;

    GtkApplication *app = gtk_application_new(
        "io.github.sohmmhadgut95.studentmgmt",
#if GLIB_CHECK_VERSION(2, 74, 0)
        G_APPLICATION_DEFAULT_FLAGS
#else
        G_APPLICATION_FLAGS_NONE
#endif
    );
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), (gpointer)data_path);

    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
