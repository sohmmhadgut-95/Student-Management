#include "ui.h"

#include "storage.h"
#include "student.h"
#include "validation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    COL_ID = 0,
    COL_NAME,
    COL_AGE,
    COL_COURSE,
    COL_GPA,
    COL_COUNT
};

typedef struct {
    GtkWidget *window;
    GtkWidget *header_bar;
    GtkWidget *nav_list;
    GtkWidget *content_stack;

    /* Notification banner */
    GtkWidget *banner_revealer;
    GtkWidget *banner_box;
    GtkWidget *banner_label;
    guint banner_timer_id;

    /* Dashboard widgets */
    GtkWidget *stat_total_value;
    GtkWidget *stat_available_value;
    GtkWidget *stat_avg_gpa_value;
    GtkWidget *stat_courses_value;
    GtkWidget *stat_gpa_range_label;
    GtkWidget *course_dist_box;

    /* Students list widgets */
    GtkWidget *search_entry;
    GtkWidget *course_filter_combo;
    GtkWidget *sort_combo;
    GtkWidget *sort_dir_btn;
    GtkWidget *list_stack;
    GtkWidget *empty_title_label;
    GtkWidget *empty_desc_label;
    GtkWidget *empty_action_btn;
    GtkWidget *tree_view;
    GtkListStore *list_store;
    GtkWidget *match_count_label;
    GtkWidget *btn_view;
    GtkWidget *btn_edit;
    GtkWidget *btn_delete;
    bool updating_filters;
    bool sort_ascending;
    StudentSortField sort_field;

    /* Add Student form widgets */
    GtkWidget *add_id_entry;
    GtkWidget *add_name_entry;
    GtkWidget *add_age_entry;
    GtkWidget *add_course_entry;
    GtkWidget *add_gpa_entry;
    GtkWidget *add_error_label;

    /* Data tools summary */
    GtkWidget *data_path_label;
    GtkWidget *data_summary_label;

    /* Backing model & config */
    StudentStore *store;
    char data_path[1024];
} AppState;

static const char *APP_CSS =
    "window {"
    "  background-color: #f4f6f9;"
    "  color: #1f2937;"
    "}"
    ".sidebar {"
    "  background-color: #ffffff;"
    "  border-right: 1px solid #e2e8f0;"
    "}"
    ".sidebar-heading {"
    "  font-size: 11px;"
    "  font-weight: 700;"
    "  letter-spacing: 0.06em;"
    "  color: #64748b;"
    "}"
    ".nav-list {"
    "  background-color: transparent;"
    "}"
    ".nav-list row {"
    "  border-radius: 7px;"
    "  margin: 2px 10px;"
    "  padding: 9px 12px;"
    "  color: #334155;"
    "}"
    ".nav-list row:hover {"
    "  background-color: #f1f5f9;"
    "}"
    ".nav-list row:selected {"
    "  background-color: #e8f0fe;"
    "  color: #1d4ed8;"
    "  font-weight: 600;"
    "}"
    ".page-title {"
    "  font-size: 20px;"
    "  font-weight: 700;"
    "  color: #0f172a;"
    "}"
    ".page-subtitle {"
    "  font-size: 13px;"
    "  color: #64748b;"
    "}"
    ".card {"
    "  background-color: #ffffff;"
    "  border: 1px solid #e2e8f0;"
    "  border-radius: 10px;"
    "  padding: 16px;"
    "}"
    ".section-title {"
    "  font-size: 14px;"
    "  font-weight: 700;"
    "  color: #1e293b;"
    "}"
    ".stat-label {"
    "  font-size: 12px;"
    "  font-weight: 600;"
    "  color: #64748b;"
    "}"
    ".stat-value {"
    "  font-size: 26px;"
    "  font-weight: 700;"
    "  color: #0f172a;"
    "}"
    ".stat-meta {"
    "  font-size: 12px;"
    "  color: #64748b;"
    "}"
    ".primary-btn {"
    "  background-image: none;"
    "  background-color: #2563eb;"
    "  color: #ffffff;"
    "  border: 1px solid #1d4ed8;"
    "  border-radius: 7px;"
    "  padding: 6px 14px;"
    "  font-weight: 600;"
    "}"
    ".primary-btn:hover {"
    "  background-color: #1d4ed8;"
    "}"
    ".danger-btn {"
    "  background-image: none;"
    "  background-color: #ffffff;"
    "  color: #dc2626;"
    "  border: 1px solid #fca5a5;"
    "  border-radius: 7px;"
    "  padding: 6px 14px;"
    "  font-weight: 600;"
    "}"
    ".danger-btn:hover {"
    "  background-color: #fef2f2;"
    "}"
    ".danger-solid-btn {"
    "  background-image: none;"
    "  background-color: #dc2626;"
    "  color: #ffffff;"
    "  border: 1px solid #b91c1c;"
    "  border-radius: 7px;"
    "  padding: 6px 14px;"
    "  font-weight: 600;"
    "}"
    ".field-label {"
    "  font-size: 13px;"
    "  font-weight: 600;"
    "  color: #334155;"
    "}"
    ".field-hint {"
    "  font-size: 11px;"
    "  color: #64748b;"
    "}"
    ".error-text {"
    "  font-size: 12px;"
    "  font-weight: 600;"
    "  color: #b91c1c;"
    "}"
    ".banner-success {"
    "  background-color: #ecfdf5;"
    "  border: 1px solid #6ee7b7;"
    "  color: #065f46;"
    "  border-radius: 8px;"
    "  padding: 8px 12px;"
    "}"
    ".banner-warning {"
    "  background-color: #fffbeb;"
    "  border: 1px solid #fcd34d;"
    "  color: #92400e;"
    "  border-radius: 8px;"
    "  padding: 8px 12px;"
    "}"
    ".banner-error {"
    "  background-color: #fef2f2;"
    "  border: 1px solid #fca5a5;"
    "  color: #991b1b;"
    "  border-radius: 8px;"
    "  padding: 8px 12px;"
    "}"
    ".banner-info {"
    "  background-color: #eff6ff;"
    "  border: 1px solid #93c5fd;"
    "  color: #1e40af;"
    "  border-radius: 8px;"
    "  padding: 8px 12px;"
    "}"
    ".empty-title {"
    "  font-size: 16px;"
    "  font-weight: 700;"
    "  color: #334155;"
    "}"
    ".empty-desc {"
    "  font-size: 13px;"
    "  color: #64748b;"
    "}"
    ".data-table {"
    "  background-color: #ffffff;"
    "  border-radius: 8px;"
    "}"
    ".data-table header button {"
    "  background-image: none;"
    "  background-color: #f8fafc;"
    "  border: none;"
    "  border-bottom: 1px solid #e2e8f0;"
    "  color: #475569;"
    "  font-weight: 700;"
    "  font-size: 12px;"
    "  padding: 8px 10px;"
    "}"
    "progressbar trough {"
    "  min-height: 8px;"
    "  border-radius: 4px;"
    "  background-color: #e2e8f0;"
    "}"
    "progressbar progress {"
    "  min-height: 8px;"
    "  border-radius: 4px;"
    "  background-color: #2563eb;"
    "}"
    ".detail-key {"
    "  font-size: 12px;"
    "  font-weight: 600;"
    "  color: #64748b;"
    "}"
    ".detail-val {"
    "  font-size: 14px;"
    "  font-weight: 600;"
    "  color: #0f172a;"
    "}"
    ".monospace {"
    "  font-family: monospace;"
    "  font-size: 12px;"
    "  color: #334155;"
    "}";

/* ---- Helpers ---- */

static void add_css_class(GtkWidget *w, const char *cls) {
    GtkStyleContext *ctx = gtk_widget_get_style_context(w);
    gtk_style_context_add_class(ctx, cls);
}

static void remove_banner_classes(GtkWidget *w) {
    GtkStyleContext *ctx = gtk_widget_get_style_context(w);
    gtk_style_context_remove_class(ctx, "banner-success");
    gtk_style_context_remove_class(ctx, "banner-warning");
    gtk_style_context_remove_class(ctx, "banner-error");
    gtk_style_context_remove_class(ctx, "banner-info");
}

static gboolean hide_banner_timeout(gpointer user_data) {
    AppState *app = (AppState *)user_data;
    app->banner_timer_id = 0;
    gtk_revealer_set_reveal_child(GTK_REVEALER(app->banner_revealer), FALSE);
    return G_SOURCE_REMOVE;
}

static void show_banner(AppState *app, const char *kind, const char *message, bool auto_hide) {
    if (app->banner_timer_id != 0) {
        g_source_remove(app->banner_timer_id);
        app->banner_timer_id = 0;
    }

    remove_banner_classes(app->banner_box);
    if (strcmp(kind, "success") == 0) {
        add_css_class(app->banner_box, "banner-success");
    } else if (strcmp(kind, "warning") == 0) {
        add_css_class(app->banner_box, "banner-warning");
    } else if (strcmp(kind, "error") == 0) {
        add_css_class(app->banner_box, "banner-error");
    } else {
        add_css_class(app->banner_box, "banner-info");
    }

    gtk_label_set_text(GTK_LABEL(app->banner_label), message);
    gtk_revealer_set_reveal_child(GTK_REVEALER(app->banner_revealer), TRUE);

    if (auto_hide) {
        app->banner_timer_id = g_timeout_add(4500, hide_banner_timeout, app);
    }
}

static void on_banner_close(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppState *app = (AppState *)user_data;
    if (app->banner_timer_id != 0) {
        g_source_remove(app->banner_timer_id);
        app->banner_timer_id = 0;
    }
    gtk_revealer_set_reveal_child(GTK_REVEALER(app->banner_revealer), FALSE);
}

static void free_app_state(gpointer user_data) {
    AppState *app = (AppState *)user_data;
    if (!app) {
        return;
    }
    if (app->banner_timer_id != 0) {
        g_source_remove(app->banner_timer_id);
        app->banner_timer_id = 0;
    }
    free(app->store);
    free(app);
}

static void switch_page(AppState *app, const char *page_name) {
    gtk_stack_set_visible_child_name(GTK_STACK(app->content_stack), page_name);
    int row_idx = 0;
    if (strcmp(page_name, "dashboard") == 0) {
        row_idx = 0;
    } else if (strcmp(page_name, "students") == 0) {
        row_idx = 1;
    } else if (strcmp(page_name, "add") == 0) {
        row_idx = 2;
    } else if (strcmp(page_name, "tools") == 0) {
        row_idx = 3;
    }
    GtkListBoxRow *row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(app->nav_list), row_idx);
    if (row) {
        gtk_list_box_select_row(GTK_LIST_BOX(app->nav_list), row);
    }
}

static void update_selection_buttons(AppState *app) {
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(app->tree_view));
    gboolean has_sel = gtk_tree_selection_get_selected(sel, NULL, NULL);
    gtk_widget_set_sensitive(app->btn_view, has_sel);
    gtk_widget_set_sensitive(app->btn_edit, has_sel);
    gtk_widget_set_sensitive(app->btn_delete, has_sel);
}

static bool get_selected_student_id(AppState *app, int *out_id) {
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(app->tree_view));
    GtkTreeModel *model = NULL;
    GtkTreeIter iter;
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) {
        return false;
    }
    gint id = 0;
    gtk_tree_model_get(model, &iter, COL_ID, &id, -1);
    *out_id = (int)id;
    return true;
}

static void clear_container_children(GtkWidget *container) {
    GList *children = gtk_container_get_children(GTK_CONTAINER(container));
    for (GList *l = children; l != NULL; l = l->next) {
        gtk_widget_destroy(GTK_WIDGET(l->data));
    }
    g_list_free(children);
}

static void refresh_course_filter(AppState *app) {
    app->updating_filters = true;

    gchar *active_text = gtk_combo_box_text_get_active_text(
        GTK_COMBO_BOX_TEXT(app->course_filter_combo));
    char prev_course[STUDENT_COURSE_BUF_SIZE] = {0};
    if (active_text && strcmp(active_text, "All Courses") != 0) {
        validation_safe_copy(prev_course, sizeof(prev_course), active_text);
    }
    g_free(active_text);

    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(app->course_filter_combo));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->course_filter_combo), "All Courses");

    char courses[MAX_COURSE_STATS][STUDENT_COURSE_BUF_SIZE];
    size_t count = student_store_list_courses(app->store, courses, MAX_COURSE_STATS);
    int restore_idx = 0;
    for (size_t i = 0; i < count; i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->course_filter_combo), courses[i]);
        if (prev_course[0] != '\0' && validation_equals_icase(courses[i], prev_course)) {
            restore_idx = (int)i + 1;
        }
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->course_filter_combo), restore_idx);
    app->updating_filters = false;
}

static void refresh_table_only(AppState *app) {
    student_store_sort(app->store, app->sort_field, app->sort_ascending);

    const char *query = gtk_entry_get_text(GTK_ENTRY(app->search_entry));
    gchar *course_text = gtk_combo_box_text_get_active_text(
        GTK_COMBO_BOX_TEXT(app->course_filter_combo));
    const char *course_filter = NULL;
    if (course_text && strcmp(course_text, "All Courses") != 0) {
        course_filter = course_text;
    }

    size_t indices[MAX_STUDENTS];
    size_t matched = student_store_search(app->store, query, course_filter, indices, MAX_STUDENTS);
    g_free(course_text);

    gtk_list_store_clear(app->list_store);
    for (size_t i = 0; i < matched; i++) {
        const Student *s = &app->store->items[indices[i]];
        GtkTreeIter iter;
        gtk_list_store_append(app->list_store, &iter);
        gtk_list_store_set(app->list_store, &iter,
                           COL_ID, s->id,
                           COL_NAME, s->name,
                           COL_AGE, s->age,
                           COL_COURSE, s->course,
                           COL_GPA, s->gpa,
                           -1);
    }

    char count_buf[128];
    if (matched == app->store->count) {
        snprintf(count_buf, sizeof(count_buf),
                 "Showing %zu student%s",
                 matched, matched == 1 ? "" : "s");
    } else {
        snprintf(count_buf, sizeof(count_buf),
                 "Showing %zu of %zu student%s",
                 matched, app->store->count, app->store->count == 1 ? "" : "s");
    }
    gtk_label_set_text(GTK_LABEL(app->match_count_label), count_buf);

    if (app->store->count == 0) {
        gtk_label_set_text(GTK_LABEL(app->empty_title_label), "No student records yet");
        gtk_label_set_text(GTK_LABEL(app->empty_desc_label),
                           "Add your first student or import records from a CSV file to get started.");
        gtk_button_set_label(GTK_BUTTON(app->empty_action_btn), "Add Student");
        gtk_stack_set_visible_child_name(GTK_STACK(app->list_stack), "empty");
    } else if (matched == 0) {
        gtk_label_set_text(GTK_LABEL(app->empty_title_label), "No matching students");
        gtk_label_set_text(GTK_LABEL(app->empty_desc_label),
                           "Try adjusting your search query or course filter.");
        gtk_button_set_label(GTK_BUTTON(app->empty_action_btn), "Clear Filters");
        gtk_stack_set_visible_child_name(GTK_STACK(app->list_stack), "empty");
    } else {
        gtk_stack_set_visible_child_name(GTK_STACK(app->list_stack), "table");
    }

    update_selection_buttons(app);
}

static void refresh_dashboard(AppState *app) {
    StudentStats stats;
    student_store_compute_stats(app->store, &stats);

    char buf[128];
    snprintf(buf, sizeof(buf), "%zu", stats.total_students);
    gtk_label_set_text(GTK_LABEL(app->stat_total_value), buf);

    snprintf(buf, sizeof(buf), "%zu", stats.capacity - stats.total_students);
    gtk_label_set_text(GTK_LABEL(app->stat_available_value), buf);

    if (stats.total_students > 0) {
        snprintf(buf, sizeof(buf), "%.2f", stats.average_gpa);
        gtk_label_set_text(GTK_LABEL(app->stat_avg_gpa_value), buf);

        snprintf(buf, sizeof(buf), "Range: %.2f – %.2f (scale 0.0–10.0)",
                 stats.min_gpa, stats.max_gpa);
        gtk_label_set_text(GTK_LABEL(app->stat_gpa_range_label), buf);
    } else {
        gtk_label_set_text(GTK_LABEL(app->stat_avg_gpa_value), "—");
        gtk_label_set_text(GTK_LABEL(app->stat_gpa_range_label), "No records yet");
    }

    snprintf(buf, sizeof(buf), "%zu", stats.unique_courses);
    gtk_label_set_text(GTK_LABEL(app->stat_courses_value), buf);

    /* Rebuild course distribution bars */
    clear_container_children(app->course_dist_box);
    if (stats.course_count == 0) {
        GtkWidget *empty = gtk_label_new("Add student records to view course distribution.");
        add_css_class(empty, "page-subtitle");
        gtk_label_set_xalign(GTK_LABEL(empty), 0.0f);
        gtk_box_pack_start(GTK_BOX(app->course_dist_box), empty, FALSE, FALSE, 4);
    } else {
        size_t limit = stats.course_count < 8 ? stats.course_count : 8;
        for (size_t i = 0; i < limit; i++) {
            const CourseStat *cs = &stats.courses[i];
            double frac = (double)cs->count / (double)stats.total_students;

            GtkWidget *row = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
            GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

            GtkWidget *name_lbl = gtk_label_new(cs->course);
            gtk_label_set_xalign(GTK_LABEL(name_lbl), 0.0f);
            add_css_class(name_lbl, "field-label");

            char right_buf[64];
            snprintf(right_buf, sizeof(right_buf), "%zu (%.0f%%)", cs->count, frac * 100.0);
            GtkWidget *cnt_lbl = gtk_label_new(right_buf);
            add_css_class(cnt_lbl, "stat-meta");

            gtk_box_pack_start(GTK_BOX(top), name_lbl, TRUE, TRUE, 0);
            gtk_box_pack_end(GTK_BOX(top), cnt_lbl, FALSE, FALSE, 0);

            GtkWidget *bar = gtk_progress_bar_new();
            gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), frac);

            gtk_box_pack_start(GTK_BOX(row), top, FALSE, FALSE, 0);
            gtk_box_pack_start(GTK_BOX(row), bar, FALSE, FALSE, 0);
            gtk_box_pack_start(GTK_BOX(app->course_dist_box), row, FALSE, FALSE, 4);
        }
        if (stats.unique_courses > limit) {
            char more_buf[64];
            snprintf(more_buf, sizeof(more_buf),
                     "+ %zu more course%s",
                     stats.unique_courses - limit,
                     (stats.unique_courses - limit) == 1 ? "" : "s");
            GtkWidget *more = gtk_label_new(more_buf);
            add_css_class(more, "stat-meta");
            gtk_label_set_xalign(GTK_LABEL(more), 0.0f);
            gtk_box_pack_start(GTK_BOX(app->course_dist_box), more, FALSE, FALSE, 2);
        }
    }
    gtk_widget_show_all(app->course_dist_box);
}

static void refresh_all(AppState *app) {
    char sub[128];
    snprintf(sub, sizeof(sub), "%zu / %d student record%s",
             app->store->count, MAX_STUDENTS,
             app->store->count == 1 ? "" : "s");
    gtk_header_bar_set_subtitle(GTK_HEADER_BAR(app->header_bar), sub);

    char data_summary[160];
    snprintf(data_summary, sizeof(data_summary),
             "Currently loaded: %zu record%s (format V%u with CRC32 integrity verification).",
             app->store->count,
             app->store->count == 1 ? "" : "s",
             STORAGE_VERSION);
    gtk_label_set_text(GTK_LABEL(app->data_summary_label), data_summary);

    refresh_course_filter(app);
    refresh_table_only(app);
    refresh_dashboard(app);
}

/* ---- GPA cell formatter ---- */

static void format_gpa_cell(GtkTreeViewColumn *col,
                            GtkCellRenderer *renderer,
                            GtkTreeModel *model,
                            GtkTreeIter *iter,
                            gpointer user_data) {
    (void)col;
    (void)user_data;
    gdouble gpa = 0.0;
    gtk_tree_model_get(model, iter, COL_GPA, &gpa, -1);
    char buf[32];
    snprintf(buf, sizeof(buf), "%.2f", gpa);
    g_object_set(renderer, "text", buf, NULL);
}

/* ---- Persist helper ---- */

static bool persist_store(AppState *app, char *err_buf, size_t err_size) {
    StudentStatus st = storage_save(app->store, app->data_path, err_buf, err_size);
    return st == STUDENT_OK;
}

/* ---- Add Student form callbacks ---- */

static void clear_add_form(AppState *app) {
    gtk_entry_set_text(GTK_ENTRY(app->add_id_entry), "");
    gtk_entry_set_text(GTK_ENTRY(app->add_name_entry), "");
    gtk_entry_set_text(GTK_ENTRY(app->add_age_entry), "");
    gtk_entry_set_text(GTK_ENTRY(app->add_course_entry), "");
    gtk_entry_set_text(GTK_ENTRY(app->add_gpa_entry), "");
    gtk_label_set_text(GTK_LABEL(app->add_error_label), "");
    gtk_widget_grab_focus(app->add_id_entry);
}

static void on_add_clear_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    clear_add_form((AppState *)user_data);
}

static void on_add_submit(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    AppState *app = (AppState *)user_data;
    char err[256] = {0};

    Student s;
    memset(&s, 0, sizeof(s));

    if (validation_parse_id(gtk_entry_get_text(GTK_ENTRY(app->add_id_entry)),
                            &s.id, err, sizeof(err)) != VALID_OK ||
        validation_validate_name(gtk_entry_get_text(GTK_ENTRY(app->add_name_entry)),
                                 s.name, sizeof(s.name), err, sizeof(err)) != VALID_OK ||
        validation_parse_age(gtk_entry_get_text(GTK_ENTRY(app->add_age_entry)),
                             &s.age, err, sizeof(err)) != VALID_OK ||
        validation_validate_course(gtk_entry_get_text(GTK_ENTRY(app->add_course_entry)),
                                   s.course, sizeof(s.course), err, sizeof(err)) != VALID_OK ||
        validation_parse_gpa(gtk_entry_get_text(GTK_ENTRY(app->add_gpa_entry)),
                             &s.gpa, err, sizeof(err)) != VALID_OK) {
        gtk_label_set_text(GTK_LABEL(app->add_error_label), err);
        return;
    }

    StudentStatus add_st = student_store_add(app->store, &s, err, sizeof(err));
    if (add_st != STUDENT_OK) {
        gtk_label_set_text(GTK_LABEL(app->add_error_label), err);
        return;
    }

    if (!persist_store(app, err, sizeof(err))) {
        /* Roll back in-memory addition if disk write fails. */
        (void)student_store_delete(app->store, s.id, NULL, 0);
        gtk_label_set_text(GTK_LABEL(app->add_error_label), err);
        show_banner(app, "error", err, false);
        return;
    }

    char msg[256];
    snprintf(msg, sizeof(msg), "Added student #%d (%s).", s.id, s.name);
    clear_add_form(app);
    refresh_all(app);
    show_banner(app, "success", msg, true);
}

/* ---- View Student Dialog ---- */

static void show_student_details_dialog(AppState *app, int student_id) {
    const Student *s = student_store_get(app->store, student_id);
    if (!s) {
        show_banner(app, "error", "Selected student record was not found.", true);
        return;
    }

    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "Student Details",
        GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "Close", GTK_RESPONSE_CLOSE,
        NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 380, -1);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 20);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 20);

    char id_buf[32], age_buf[32], gpa_buf[32];
    snprintf(id_buf, sizeof(id_buf), "%d", s->id);
    snprintf(age_buf, sizeof(age_buf), "%d years", s->age);
    snprintf(gpa_buf, sizeof(gpa_buf), "%.2f / 10.00", s->gpa);

    const char *keys[5] = { "Student ID", "Full Name", "Age", "Course", "GPA" };
    const char *vals[5] = { id_buf, s->name, age_buf, s->course, gpa_buf };

    for (int i = 0; i < 5; i++) {
        GtkWidget *k = gtk_label_new(keys[i]);
        gtk_label_set_xalign(GTK_LABEL(k), 0.0f);
        add_css_class(k, "detail-key");

        GtkWidget *v = gtk_label_new(vals[i]);
        gtk_label_set_xalign(GTK_LABEL(v), 0.0f);
        gtk_label_set_selectable(GTK_LABEL(v), TRUE);
        add_css_class(v, "detail-val");

        gtk_grid_attach(GTK_GRID(grid), k, 0, i, 1, 1);
        gtk_grid_attach(GTK_GRID(grid), v, 1, i, 1, 1);
    }

    gtk_container_add(GTK_CONTAINER(content), grid);
    gtk_widget_show_all(dlg);
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

static void on_view_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppState *app = (AppState *)user_data;
    int id = 0;
    if (get_selected_student_id(app, &id)) {
        show_student_details_dialog(app, id);
    }
}

/* ---- Edit Student Dialog (validated in place before mutating) ---- */

static void open_edit_dialog(AppState *app, int student_id) {
    const Student *existing = student_store_get(app->store, student_id);
    if (!existing) {
        show_banner(app, "error", "Selected student record was not found.", true);
        return;
    }

    Student snapshot = *existing;

    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        "Edit Student",
        GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Save Changes", GTK_RESPONSE_ACCEPT,
        NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 420, -1);

    GtkWidget *accept_btn = gtk_dialog_get_widget_for_response(GTK_DIALOG(dlg), GTK_RESPONSE_ACCEPT);
    if (accept_btn) {
        add_css_class(accept_btn, "primary-btn");
    }

    GtkWidget *area = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 18);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 14);

    char id_buf[32], age_buf[32], gpa_buf[32];
    snprintf(id_buf, sizeof(id_buf), "%d", snapshot.id);
    snprintf(age_buf, sizeof(age_buf), "%d", snapshot.age);
    snprintf(gpa_buf, sizeof(gpa_buf), "%.2f", snapshot.gpa);

    GtkWidget *id_val = gtk_label_new(id_buf);
    gtk_label_set_xalign(GTK_LABEL(id_val), 0.0f);
    add_css_class(id_val, "detail-val");

    GtkWidget *name_e = gtk_entry_new();
    gtk_entry_set_max_length(GTK_ENTRY(name_e), STUDENT_NAME_BUF_SIZE - 1);
    gtk_entry_set_text(GTK_ENTRY(name_e), snapshot.name);
    gtk_widget_set_hexpand(name_e, TRUE);

    GtkWidget *age_e = gtk_entry_new();
    gtk_entry_set_max_length(GTK_ENTRY(age_e), 3);
    gtk_entry_set_text(GTK_ENTRY(age_e), age_buf);

    GtkWidget *course_e = gtk_entry_new();
    gtk_entry_set_max_length(GTK_ENTRY(course_e), STUDENT_COURSE_BUF_SIZE - 1);
    gtk_entry_set_text(GTK_ENTRY(course_e), snapshot.course);

    GtkWidget *gpa_e = gtk_entry_new();
    gtk_entry_set_max_length(GTK_ENTRY(gpa_e), 8);
    gtk_entry_set_text(GTK_ENTRY(gpa_e), gpa_buf);

    const char *labels[5] = { "Student ID", "Name", "Age", "Course", "GPA (0.0–10.0)" };
    GtkWidget *widgets[5] = { id_val, name_e, age_e, course_e, gpa_e };
    for (int i = 0; i < 5; i++) {
        GtkWidget *l = gtk_label_new(labels[i]);
        gtk_label_set_xalign(GTK_LABEL(l), 0.0f);
        add_css_class(l, "field-label");
        gtk_grid_attach(GTK_GRID(grid), l, 0, i, 1, 1);
        gtk_grid_attach(GTK_GRID(grid), widgets[i], 1, i, 1, 1);
    }

    GtkWidget *err_lbl = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(err_lbl), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(err_lbl), TRUE);
    add_css_class(err_lbl, "error-text");

    gtk_box_pack_start(GTK_BOX(vbox), grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), err_lbl, FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(area), vbox);
    gtk_widget_show_all(dlg);

    while (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char err[256] = {0};
        char new_name[STUDENT_NAME_BUF_SIZE];
        char new_course[STUDENT_COURSE_BUF_SIZE];
        int new_age = 0;
        double new_gpa = 0.0;

        if (validation_validate_name(gtk_entry_get_text(GTK_ENTRY(name_e)),
                                     new_name, sizeof(new_name), err, sizeof(err)) != VALID_OK ||
            validation_parse_age(gtk_entry_get_text(GTK_ENTRY(age_e)),
                                 &new_age, err, sizeof(err)) != VALID_OK ||
            validation_validate_course(gtk_entry_get_text(GTK_ENTRY(course_e)),
                                       new_course, sizeof(new_course), err, sizeof(err)) != VALID_OK ||
            validation_parse_gpa(gtk_entry_get_text(GTK_ENTRY(gpa_e)),
                                 &new_gpa, err, sizeof(err)) != VALID_OK) {
            gtk_label_set_text(GTK_LABEL(err_lbl), err);
            continue;
        }

        StudentStatus up_st = student_store_update(app->store, snapshot.id,
                                                   new_name, new_age,
                                                   new_course, new_gpa,
                                                   err, sizeof(err));
        if (up_st != STUDENT_OK) {
            gtk_label_set_text(GTK_LABEL(err_lbl), err);
            continue;
        }

        if (!persist_store(app, err, sizeof(err))) {
            /* Roll back to original snapshot on save failure. */
            (void)student_store_update(app->store, snapshot.id,
                                       snapshot.name, snapshot.age,
                                       snapshot.course, snapshot.gpa,
                                       NULL, 0);
            gtk_label_set_text(GTK_LABEL(err_lbl), err);
            continue;
        }

        char msg[256];
        snprintf(msg, sizeof(msg), "Updated student #%d (%s).", snapshot.id, new_name);
        refresh_all(app);
        show_banner(app, "success", msg, true);
        break;
    }

    gtk_widget_destroy(dlg);
}

static void on_edit_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppState *app = (AppState *)user_data;
    int id = 0;
    if (get_selected_student_id(app, &id)) {
        open_edit_dialog(app, id);
    }
}

/* ---- Delete Student with Confirmation ---- */

static void confirm_and_delete(AppState *app, int student_id) {
    const Student *existing = student_store_get(app->store, student_id);
    if (!existing) {
        show_banner(app, "error", "Selected student record was not found.", true);
        return;
    }

    Student snapshot = *existing;

    GtkWidget *dlg = gtk_message_dialog_new(
        GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_WARNING,
        GTK_BUTTONS_NONE,
        "Delete student #%d (%s)?",
        snapshot.id, snapshot.name);
    gtk_message_dialog_format_secondary_text(
        GTK_MESSAGE_DIALOG(dlg),
        "This permanently removes the record from %s. A backup of the previous file is saved as .bak.",
        app->data_path);
    gtk_dialog_add_button(GTK_DIALOG(dlg), "Cancel", GTK_RESPONSE_CANCEL);
    GtkWidget *del_btn = gtk_dialog_add_button(GTK_DIALOG(dlg), "Delete", GTK_RESPONSE_ACCEPT);
    add_css_class(del_btn, "danger-solid-btn");

    gint resp = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);

    if (resp != GTK_RESPONSE_ACCEPT) {
        return;
    }

    char err[256] = {0};
    StudentStatus del_st = student_store_delete(app->store, snapshot.id, err, sizeof(err));
    if (del_st != STUDENT_OK) {
        show_banner(app, "error", err, false);
        return;
    }

    if (!persist_store(app, err, sizeof(err))) {
        (void)student_store_add(app->store, &snapshot, NULL, 0);
        show_banner(app, "error", err, false);
        return;
    }

    char msg[256];
    snprintf(msg, sizeof(msg), "Deleted student #%d (%s).", snapshot.id, snapshot.name);
    refresh_all(app);
    show_banner(app, "success", msg, true);
}

static void on_delete_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppState *app = (AppState *)user_data;
    int id = 0;
    if (get_selected_student_id(app, &id)) {
        confirm_and_delete(app, id);
    }
}

/* ---- Table & filter callbacks ---- */

static void on_selection_changed(GtkTreeSelection *sel, gpointer user_data) {
    (void)sel;
    update_selection_buttons((AppState *)user_data);
}

static void on_row_activated(GtkTreeView *tree,
                             GtkTreePath *path,
                             GtkTreeViewColumn *col,
                             gpointer user_data) {
    (void)tree;
    (void)path;
    (void)col;
    AppState *app = (AppState *)user_data;
    int id = 0;
    if (get_selected_student_id(app, &id)) {
        open_edit_dialog(app, id);
    }
}

static gboolean on_tree_key_press(GtkWidget *widget, GdkEventKey *event, gpointer user_data) {
    (void)widget;
    AppState *app = (AppState *)user_data;
    if (event->keyval == GDK_KEY_Delete || event->keyval == GDK_KEY_BackSpace) {
        int id = 0;
        if (get_selected_student_id(app, &id)) {
            confirm_and_delete(app, id);
            return TRUE;
        }
    }
    return FALSE;
}

static void on_search_changed(GtkSearchEntry *entry, gpointer user_data) {
    (void)entry;
    AppState *app = (AppState *)user_data;
    if (!app->updating_filters) {
        refresh_table_only(app);
    }
}

static void on_filter_changed(GtkComboBox *combo, gpointer user_data) {
    (void)combo;
    AppState *app = (AppState *)user_data;
    if (!app->updating_filters) {
        refresh_table_only(app);
    }
}

static void on_sort_combo_changed(GtkComboBox *combo, gpointer user_data) {
    AppState *app = (AppState *)user_data;
    int idx = gtk_combo_box_get_active(combo);
    if (idx >= 0 && idx <= SORT_BY_GPA) {
        app->sort_field = (StudentSortField)idx;
        refresh_table_only(app);
    }
}

static void on_sort_dir_clicked(GtkButton *btn, gpointer user_data) {
    AppState *app = (AppState *)user_data;
    app->sort_ascending = !app->sort_ascending;
    gtk_button_set_label(btn, app->sort_ascending ? "Asc ↑" : "Desc ↓");
    refresh_table_only(app);
}

static void on_column_header_clicked(GtkTreeViewColumn *col, gpointer user_data) {
    AppState *app = (AppState *)user_data;
    StudentSortField field = (StudentSortField)GPOINTER_TO_INT(
        g_object_get_data(G_OBJECT(col), "sort-field"));
    if (app->sort_field == field) {
        app->sort_ascending = !app->sort_ascending;
    } else {
        app->sort_field = field;
        app->sort_ascending = true;
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->sort_combo), (int)app->sort_field);
    gtk_button_set_label(GTK_BUTTON(app->sort_dir_btn), app->sort_ascending ? "Asc ↑" : "Desc ↓");
    refresh_table_only(app);
}

static void on_empty_action_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppState *app = (AppState *)user_data;
    if (app->store->count == 0) {
        switch_page(app, "add");
        gtk_widget_grab_focus(app->add_id_entry);
    } else {
        app->updating_filters = true;
        gtk_entry_set_text(GTK_ENTRY(app->search_entry), "");
        gtk_combo_box_set_active(GTK_COMBO_BOX(app->course_filter_combo), 0);
        app->updating_filters = false;
        refresh_table_only(app);
    }
}

/* ---- Data Tools callbacks (CSV / Backup / Restore) ---- */

static void on_export_csv_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppState *app = (AppState *)user_data;
    if (app->store->count == 0) {
        show_banner(app, "warning", "There are no student records to export.", true);
        return;
    }

    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Export Students to CSV",
        GTK_WINDOW(app->window),
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Export", GTK_RESPONSE_ACCEPT,
        NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dlg), TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dlg), "students.csv");

    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "CSV Files (*.csv)");
    gtk_file_filter_add_pattern(filter, "*.csv");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dlg), filter);

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        char err[256] = {0};
        if (storage_export_csv(app->store, filename, err, sizeof(err)) == STUDENT_OK) {
            char msg[512];
            snprintf(msg, sizeof(msg), "Exported %zu record%s to CSV.",
                     app->store->count, app->store->count == 1 ? "" : "s");
            show_banner(app, "success", msg, true);
        } else {
            show_banner(app, "error", err, false);
        }
        g_free(filename);
    }
    gtk_widget_destroy(dlg);
}

static void on_import_csv_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppState *app = (AppState *)user_data;

    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Import Students from CSV",
        GTK_WINDOW(app->window),
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Import", GTK_RESPONSE_ACCEPT,
        NULL);

    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "CSV Files (*.csv)");
    gtk_file_filter_add_pattern(filter, "*.csv");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dlg), filter);

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        char err[256] = {0};
        size_t added = 0;
        size_t skipped = 0;
        StudentStore backup_store = *app->store;

        StudentStatus st = storage_import_csv(app->store, filename, &added, &skipped, err, sizeof(err));
        if (st == STUDENT_OK) {
            if (added > 0 && !persist_store(app, err, sizeof(err))) {
                *app->store = backup_store;
                show_banner(app, "error", err, false);
            } else {
                refresh_all(app);
                char msg[256];
                snprintf(msg, sizeof(msg),
                         "CSV import complete: %zu added, %zu skipped (duplicates or invalid).",
                         added, skipped);
                show_banner(app, added > 0 ? "success" : "warning", msg, true);
            }
        } else {
            show_banner(app, "error", err, false);
        }
        g_free(filename);
    }
    gtk_widget_destroy(dlg);
}

static void on_backup_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppState *app = (AppState *)user_data;

    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Save Database Backup",
        GTK_WINDOW(app->window),
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Backup", GTK_RESPONSE_ACCEPT,
        NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dlg), TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dlg), "students_backup.dat");

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        char err[256] = {0};
        /* Ensure current in-memory data is written before copying backup. */
        if (!persist_store(app, err, sizeof(err)) ||
            storage_backup(app->data_path, filename, err, sizeof(err)) != STUDENT_OK) {
            show_banner(app, "error", err, false);
        } else {
            show_banner(app, "success", "Database backup created successfully.", true);
        }
        g_free(filename);
    }
    gtk_widget_destroy(dlg);
}

static void on_restore_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppState *app = (AppState *)user_data;

    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Restore Database Backup",
        GTK_WINDOW(app->window),
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Restore", GTK_RESPONSE_ACCEPT,
        NULL);

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));

        GtkWidget *confirm = gtk_message_dialog_new(
            GTK_WINDOW(app->window),
            GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_WARNING,
            GTK_BUTTONS_CANCEL,
            "Restore backup and replace current records?");
        gtk_message_dialog_format_secondary_text(
            GTK_MESSAGE_DIALOG(confirm),
            "The selected file will be validated before replacing %s.",
            app->data_path);
        GtkWidget *ok_btn = gtk_dialog_add_button(GTK_DIALOG(confirm), "Restore", GTK_RESPONSE_ACCEPT);
        add_css_class(ok_btn, "primary-btn");

        gint resp = gtk_dialog_run(GTK_DIALOG(confirm));
        gtk_widget_destroy(confirm);

        if (resp == GTK_RESPONSE_ACCEPT) {
            char err[256] = {0};
            StudentStatus st = storage_restore(app->store, filename, app->data_path,
                                               err, sizeof(err));
            if (st == STUDENT_OK) {
                refresh_all(app);
                char msg[256];
                snprintf(msg, sizeof(msg),
                         "Restored %zu student record%s from backup.",
                         app->store->count, app->store->count == 1 ? "" : "s");
                show_banner(app, "success", msg, true);
            } else {
                show_banner(app, "error", err, false);
            }
        }
        g_free(filename);
    }
    gtk_widget_destroy(dlg);
}

/* ---- Navigation & keyboard shortcuts ---- */

static void on_nav_row_selected(GtkListBox *box, GtkListBoxRow *row, gpointer user_data) {
    (void)box;
    if (!row) {
        return;
    }
    AppState *app = (AppState *)user_data;
    const char *page = (const char *)g_object_get_data(G_OBJECT(row), "page-name");
    if (page) {
        gtk_stack_set_visible_child_name(GTK_STACK(app->content_stack), page);
        if (strcmp(page, "students") == 0) {
            refresh_table_only(app);
        } else if (strcmp(page, "dashboard") == 0) {
            refresh_dashboard(app);
        }
    }
}

static void on_quick_add_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppState *app = (AppState *)user_data;
    switch_page(app, "add");
    gtk_widget_grab_focus(app->add_id_entry);
}

static void on_quick_view_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn;
    AppState *app = (AppState *)user_data;
    switch_page(app, "students");
    gtk_widget_grab_focus(app->search_entry);
}

static gboolean on_window_key_press(GtkWidget *widget, GdkEventKey *event, gpointer user_data) {
    (void)widget;
    AppState *app = (AppState *)user_data;
    GdkModifierType mods = event->state & (GDK_CONTROL_MASK | GDK_META_MASK);

    if (mods != 0) {
        switch (event->keyval) {
            case GDK_KEY_n:
            case GDK_KEY_N:
                switch_page(app, "add");
                gtk_widget_grab_focus(app->add_id_entry);
                return TRUE;
            case GDK_KEY_f:
            case GDK_KEY_F:
                switch_page(app, "students");
                gtk_widget_grab_focus(app->search_entry);
                return TRUE;
            case GDK_KEY_1:
                switch_page(app, "dashboard");
                return TRUE;
            case GDK_KEY_2:
                switch_page(app, "students");
                return TRUE;
            case GDK_KEY_3:
                switch_page(app, "add");
                gtk_widget_grab_focus(app->add_id_entry);
                return TRUE;
            case GDK_KEY_4:
                switch_page(app, "tools");
                return TRUE;
            default:
                break;
        }
    }
    return FALSE;
}

/* ---- Page builders ---- */

static GtkWidget *make_nav_row(const char *label_text, const char *page_name) {
    GtkWidget *row = gtk_list_box_row_new();
    GtkWidget *lbl = gtk_label_new(label_text);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
    gtk_container_add(GTK_CONTAINER(row), lbl);
    g_object_set_data(G_OBJECT(row), "page-name", (gpointer)page_name);
    return row;
}

static GtkWidget *make_stat_card(const char *title,
                                 GtkWidget **value_out,
                                 GtkWidget **meta_out,
                                 const char *meta_text) {
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    add_css_class(card, "card");
    gtk_widget_set_hexpand(card, TRUE);

    GtkWidget *lbl = gtk_label_new(title);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
    add_css_class(lbl, "stat-label");

    GtkWidget *val = gtk_label_new("0");
    gtk_label_set_xalign(GTK_LABEL(val), 0.0f);
    add_css_class(val, "stat-value");

    GtkWidget *meta = gtk_label_new(meta_text);
    gtk_label_set_xalign(GTK_LABEL(meta), 0.0f);
    add_css_class(meta, "stat-meta");

    gtk_box_pack_start(GTK_BOX(card), lbl, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(card), val, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(card), meta, FALSE, FALSE, 0);

    *value_out = val;
    if (meta_out) {
        *meta_out = meta;
    }
    return card;
}

static GtkWidget *build_dashboard_page(AppState *app) {
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);

    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 18);
    gtk_container_set_border_width(GTK_CONTAINER(page), 24);

    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget *title = gtk_label_new("Dashboard");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    add_css_class(title, "page-title");
    GtkWidget *sub = gtk_label_new("Live overview computed from persisted student records.");
    gtk_label_set_xalign(GTK_LABEL(sub), 0.0f);
    add_css_class(sub, "page-subtitle");
    gtk_box_pack_start(GTK_BOX(header), title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(header), sub, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), header, FALSE, FALSE, 0);

    /* KPI cards grid */
    GtkWidget *kpi_grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(kpi_grid), 14);
    gtk_grid_set_row_spacing(GTK_GRID(kpi_grid), 14);
    gtk_grid_set_column_homogeneous(GTK_GRID(kpi_grid), TRUE);

    char cap_meta[64];
    snprintf(cap_meta, sizeof(cap_meta), "Capacity: %d students", MAX_STUDENTS);

    GtkWidget *c1 = make_stat_card("Total Students", &app->stat_total_value, NULL, "Active records");
    GtkWidget *c2 = make_stat_card("Available Slots", &app->stat_available_value, NULL, cap_meta);
    GtkWidget *c3 = make_stat_card("Average GPA", &app->stat_avg_gpa_value,
                                   &app->stat_gpa_range_label, "No records yet");
    GtkWidget *c4 = make_stat_card("Courses", &app->stat_courses_value, NULL, "Distinct programs");

    gtk_grid_attach(GTK_GRID(kpi_grid), c1, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(kpi_grid), c2, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(kpi_grid), c3, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(kpi_grid), c4, 1, 1, 1, 1);
    gtk_box_pack_start(GTK_BOX(page), kpi_grid, FALSE, FALSE, 0);

    /* Lower split: course distribution + quick actions */
    GtkWidget *lower = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);

    GtkWidget *dist_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_css_class(dist_card, "card");
    GtkWidget *dist_title = gtk_label_new("Course Distribution");
    gtk_label_set_xalign(GTK_LABEL(dist_title), 0.0f);
    add_css_class(dist_title, "section-title");
    app->course_dist_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_box_pack_start(GTK_BOX(dist_card), dist_title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(dist_card), app->course_dist_box, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(lower), dist_card, TRUE, TRUE, 0);

    GtkWidget *actions_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_css_class(actions_card, "card");
    gtk_widget_set_size_request(actions_card, 230, -1);
    GtkWidget *act_title = gtk_label_new("Quick Actions");
    gtk_label_set_xalign(GTK_LABEL(act_title), 0.0f);
    add_css_class(act_title, "section-title");

    GtkWidget *qa_add = gtk_button_new_with_label("Add New Student");
    add_css_class(qa_add, "primary-btn");
    g_signal_connect(qa_add, "clicked", G_CALLBACK(on_quick_add_clicked), app);

    GtkWidget *qa_view = gtk_button_new_with_label("Browse Student Directory");
    g_signal_connect(qa_view, "clicked", G_CALLBACK(on_quick_view_clicked), app);

    GtkWidget *qa_export = gtk_button_new_with_label("Export Records (CSV)");
    g_signal_connect(qa_export, "clicked", G_CALLBACK(on_export_csv_clicked), app);

    GtkWidget *hint = gtk_label_new(
        "Shortcuts:\nCtrl/Cmd+N  Add Student\nCtrl/Cmd+F  Search\nCtrl/Cmd+1–4  Switch View");
    gtk_label_set_xalign(GTK_LABEL(hint), 0.0f);
    add_css_class(hint, "field-hint");
    gtk_widget_set_margin_top(hint, 10);

    gtk_box_pack_start(GTK_BOX(actions_card), act_title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(actions_card), qa_add, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(actions_card), qa_view, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(actions_card), qa_export, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(actions_card), hint, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(lower), actions_card, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(page), lower, FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(scroll), page);
    return scroll;
}

static GtkTreeViewColumn *add_table_column(GtkTreeView *tree,
                                           const char *title,
                                           int model_col,
                                           int min_width,
                                           bool expand,
                                           float xalign,
                                           StudentSortField sort_field,
                                           AppState *app,
                                           GtkTreeCellDataFunc data_func) {
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
    g_object_set(renderer,
                 "xalign", xalign,
                 "xpad", 10,
                 "ypad", 7,
                 "ellipsize", PANGO_ELLIPSIZE_END,
                 NULL);

    GtkTreeViewColumn *col = gtk_tree_view_column_new();
    gtk_tree_view_column_set_title(col, title);
    gtk_tree_view_column_pack_start(col, renderer, TRUE);
    if (data_func) {
        gtk_tree_view_column_set_cell_data_func(col, renderer, data_func, NULL, NULL);
    } else {
        gtk_tree_view_column_add_attribute(col, renderer, "text", model_col);
    }
    gtk_tree_view_column_set_min_width(col, min_width);
    gtk_tree_view_column_set_resizable(col, TRUE);
    gtk_tree_view_column_set_expand(col, expand);
    gtk_tree_view_column_set_clickable(col, TRUE);
    g_object_set_data(G_OBJECT(col), "sort-field", GINT_TO_POINTER((int)sort_field));
    g_signal_connect(col, "clicked", G_CALLBACK(on_column_header_clicked), app);
    gtk_tree_view_append_column(tree, col);
    return col;
}

static GtkWidget *build_students_page(AppState *app) {
    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(page), 24);

    /* Title row */
    GtkWidget *top_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget *title = gtk_label_new("Students");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    add_css_class(title, "page-title");
    app->match_count_label = gtk_label_new("Showing 0 students");
    gtk_label_set_xalign(GTK_LABEL(app->match_count_label), 0.0f);
    add_css_class(app->match_count_label, "page-subtitle");
    gtk_box_pack_start(GTK_BOX(header), title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(header), app->match_count_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top_row), header, TRUE, TRUE, 0);

    app->btn_view = gtk_button_new_with_label("View");
    g_signal_connect(app->btn_view, "clicked", G_CALLBACK(on_view_clicked), app);
    app->btn_edit = gtk_button_new_with_label("Edit");
    g_signal_connect(app->btn_edit, "clicked", G_CALLBACK(on_edit_clicked), app);
    app->btn_delete = gtk_button_new_with_label("Delete");
    add_css_class(app->btn_delete, "danger-btn");
    g_signal_connect(app->btn_delete, "clicked", G_CALLBACK(on_delete_clicked), app);

    GtkWidget *actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_valign(actions, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(actions), app->btn_view, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(actions), app->btn_edit, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(actions), app->btn_delete, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(top_row), actions, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), top_row, FALSE, FALSE, 0);

    /* Filter toolbar */
    GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    app->search_entry = gtk_search_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->search_entry),
                                   "Search by ID, name, or course…");
    gtk_widget_set_hexpand(app->search_entry, TRUE);
    g_signal_connect(app->search_entry, "search-changed", G_CALLBACK(on_search_changed), app);

    app->course_filter_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->course_filter_combo), "All Courses");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->course_filter_combo), 0);
    g_signal_connect(app->course_filter_combo, "changed", G_CALLBACK(on_filter_changed), app);

    app->sort_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->sort_combo), "Sort: ID");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->sort_combo), "Sort: Name");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->sort_combo), "Sort: Age");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->sort_combo), "Sort: Course");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->sort_combo), "Sort: GPA");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->sort_combo), SORT_BY_ID);
    g_signal_connect(app->sort_combo, "changed", G_CALLBACK(on_sort_combo_changed), app);

    app->sort_dir_btn = gtk_button_new_with_label("Asc ↑");
    g_signal_connect(app->sort_dir_btn, "clicked", G_CALLBACK(on_sort_dir_clicked), app);

    gtk_box_pack_start(GTK_BOX(toolbar), app->search_entry, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), app->course_filter_combo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), app->sort_combo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), app->sort_dir_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), toolbar, FALSE, FALSE, 0);

    /* Table / Empty stack inside card */
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    add_css_class(card, "card");
    gtk_container_set_border_width(GTK_CONTAINER(card), 0);

    app->list_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(app->list_stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE);

    app->list_store = gtk_list_store_new(COL_COUNT,
                                         G_TYPE_INT,
                                         G_TYPE_STRING,
                                         G_TYPE_INT,
                                         G_TYPE_STRING,
                                         G_TYPE_DOUBLE);
    app->tree_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app->list_store));
    g_object_unref(app->list_store);
    add_css_class(app->tree_view, "data-table");
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(app->tree_view), TRUE);
    gtk_tree_view_set_grid_lines(GTK_TREE_VIEW(app->tree_view), GTK_TREE_VIEW_GRID_LINES_HORIZONTAL);
    gtk_tree_view_set_activate_on_single_click(GTK_TREE_VIEW(app->tree_view), FALSE);

    add_table_column(GTK_TREE_VIEW(app->tree_view), "ID", COL_ID, 80, FALSE, 1.0f, SORT_BY_ID, app, NULL);
    add_table_column(GTK_TREE_VIEW(app->tree_view), "Name", COL_NAME, 180, TRUE, 0.0f, SORT_BY_NAME, app, NULL);
    add_table_column(GTK_TREE_VIEW(app->tree_view), "Age", COL_AGE, 70, FALSE, 0.5f, SORT_BY_AGE, app, NULL);
    add_table_column(GTK_TREE_VIEW(app->tree_view), "Course", COL_COURSE, 160, TRUE, 0.0f, SORT_BY_COURSE, app, NULL);
    add_table_column(GTK_TREE_VIEW(app->tree_view), "GPA", COL_GPA, 90, FALSE, 1.0f, SORT_BY_GPA, app, format_gpa_cell);

    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(app->tree_view));
    gtk_tree_selection_set_mode(sel, GTK_SELECTION_SINGLE);
    g_signal_connect(sel, "changed", G_CALLBACK(on_selection_changed), app);
    g_signal_connect(app->tree_view, "row-activated", G_CALLBACK(on_row_activated), app);
    g_signal_connect(app->tree_view, "key-press-event", G_CALLBACK(on_tree_key_press), app);

    GtkWidget *scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scrolled), app->tree_view);
    gtk_stack_add_named(GTK_STACK(app->list_stack), scrolled, "table");

    /* Empty state */
    GtkWidget *empty_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_valign(empty_box, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(empty_box, GTK_ALIGN_CENTER);
    gtk_container_set_border_width(GTK_CONTAINER(empty_box), 36);

    app->empty_title_label = gtk_label_new("No student records yet");
    add_css_class(app->empty_title_label, "empty-title");
    app->empty_desc_label = gtk_label_new(
        "Add your first student or import records from a CSV file to get started.");
    add_css_class(app->empty_desc_label, "empty-desc");
    gtk_label_set_justify(GTK_LABEL(app->empty_desc_label), GTK_JUSTIFY_CENTER);
    app->empty_action_btn = gtk_button_new_with_label("Add Student");
    add_css_class(app->empty_action_btn, "primary-btn");
    g_signal_connect(app->empty_action_btn, "clicked", G_CALLBACK(on_empty_action_clicked), app);

    gtk_box_pack_start(GTK_BOX(empty_box), app->empty_title_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(empty_box), app->empty_desc_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(empty_box), app->empty_action_btn, FALSE, FALSE, 6);
    gtk_stack_add_named(GTK_STACK(app->list_stack), empty_box, "empty");

    gtk_box_pack_start(GTK_BOX(card), app->list_stack, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(page), card, TRUE, TRUE, 0);

    GtkWidget *tip = gtk_label_new("Tip: Double-click a row to edit, click column headers to sort, or press Delete to remove.");
    gtk_label_set_xalign(GTK_LABEL(tip), 0.0f);
    add_css_class(tip, "field-hint");
    gtk_box_pack_start(GTK_BOX(page), tip, FALSE, FALSE, 0);

    return page;
}

static GtkWidget *make_form_row(GtkGrid *grid,
                                int row,
                                const char *label_text,
                                const char *placeholder,
                                const char *hint,
                                int max_len,
                                AppState *app) {
    GtkWidget *lbl = gtk_label_new(label_text);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
    add_css_class(lbl, "field-label");
    gtk_widget_set_valign(lbl, GTK_ALIGN_START);
    gtk_widget_set_margin_top(lbl, 6);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3);
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), placeholder);
    gtk_entry_set_max_length(GTK_ENTRY(entry), max_len);
    gtk_widget_set_hexpand(entry, TRUE);
    g_signal_connect(entry, "activate", G_CALLBACK(on_add_submit), app);

    GtkWidget *hint_lbl = gtk_label_new(hint);
    gtk_label_set_xalign(GTK_LABEL(hint_lbl), 0.0f);
    add_css_class(hint_lbl, "field-hint");

    gtk_box_pack_start(GTK_BOX(box), entry, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), hint_lbl, FALSE, FALSE, 0);

    gtk_grid_attach(grid, lbl, 0, row, 1, 1);
    gtk_grid_attach(grid, box, 1, row, 1, 1);
    return entry;
}

static GtkWidget *build_add_page(AppState *app) {
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);

    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 18);
    gtk_container_set_border_width(GTK_CONTAINER(page), 24);

    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget *title = gtk_label_new("Add Student");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    add_css_class(title, "page-title");
    GtkWidget *sub = gtk_label_new("Enter validated student details. Records are persisted immediately.");
    gtk_label_set_xalign(GTK_LABEL(sub), 0.0f);
    add_css_class(sub, "page-subtitle");
    gtk_box_pack_start(GTK_BOX(header), title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(header), sub, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), header, FALSE, FALSE, 0);

    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    add_css_class(card, "card");
    gtk_widget_set_size_request(card, 520, -1);
    gtk_widget_set_halign(card, GTK_ALIGN_START);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 18);

    app->add_id_entry = make_form_row(GTK_GRID(grid), 0, "Student ID *",
                                      "e.g. 101", "Positive unique integer", 10, app);
    app->add_name_entry = make_form_row(GTK_GRID(grid), 1, "Full Name *",
                                        "e.g. Aarav Sharma", "1–99 characters",
                                        STUDENT_NAME_BUF_SIZE - 1, app);
    app->add_age_entry = make_form_row(GTK_GRID(grid), 2, "Age *",
                                       "e.g. 20", "Whole number between 5 and 120", 3, app);
    app->add_course_entry = make_form_row(GTK_GRID(grid), 3, "Course *",
                                          "e.g. Computer Science", "1–99 characters",
                                          STUDENT_COURSE_BUF_SIZE - 1, app);
    app->add_gpa_entry = make_form_row(GTK_GRID(grid), 4, "GPA *",
                                       "e.g. 8.75", "Decimal value from 0.0 to 10.0", 8, app);

    app->add_error_label = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(app->add_error_label), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(app->add_error_label), TRUE);
    add_css_class(app->add_error_label, "error-text");

    GtkWidget *btn_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_halign(btn_row, GTK_ALIGN_END);
    GtkWidget *clear_btn = gtk_button_new_with_label("Clear Form");
    g_signal_connect(clear_btn, "clicked", G_CALLBACK(on_add_clear_clicked), app);
    GtkWidget *save_btn = gtk_button_new_with_label("Add Student");
    add_css_class(save_btn, "primary-btn");
    g_signal_connect(save_btn, "clicked", G_CALLBACK(on_add_submit), app);
    gtk_box_pack_start(GTK_BOX(btn_row), clear_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btn_row), save_btn, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(card), grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(card), app->add_error_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(card), btn_row, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), card, FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(scroll), page);
    return scroll;
}

static GtkWidget *make_tool_card(const char *title,
                                 const char *desc,
                                 const char *btn_label,
                                 bool primary,
                                 GCallback cb,
                                 AppState *app) {
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    add_css_class(card, "card");

    GtkWidget *text = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget *t = gtk_label_new(title);
    gtk_label_set_xalign(GTK_LABEL(t), 0.0f);
    add_css_class(t, "section-title");
    GtkWidget *d = gtk_label_new(desc);
    gtk_label_set_xalign(GTK_LABEL(d), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(d), TRUE);
    add_css_class(d, "page-subtitle");
    gtk_box_pack_start(GTK_BOX(text), t, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(text), d, FALSE, FALSE, 0);

    GtkWidget *btn = gtk_button_new_with_label(btn_label);
    gtk_widget_set_valign(btn, GTK_ALIGN_CENTER);
    if (primary) {
        add_css_class(btn, "primary-btn");
    }
    g_signal_connect(btn, "clicked", cb, app);

    gtk_box_pack_start(GTK_BOX(card), text, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(card), btn, FALSE, FALSE, 0);
    return card;
}

static GtkWidget *build_tools_page(AppState *app) {
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);

    GtkWidget *page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 16);
    gtk_container_set_border_width(GTK_CONTAINER(page), 24);

    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget *title = gtk_label_new("Data Tools");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0f);
    add_css_class(title, "page-title");
    GtkWidget *sub = gtk_label_new("Import, export, back up, and restore your local student database.");
    gtk_label_set_xalign(GTK_LABEL(sub), 0.0f);
    add_css_class(sub, "page-subtitle");
    gtk_box_pack_start(GTK_BOX(header), title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(header), sub, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), header, FALSE, FALSE, 0);

    /* Storage info card */
    GtkWidget *info_card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    add_css_class(info_card, "card");
    GtkWidget *info_title = gtk_label_new("Active Storage File");
    gtk_label_set_xalign(GTK_LABEL(info_title), 0.0f);
    add_css_class(info_title, "section-title");
    app->data_path_label = gtk_label_new(app->data_path);
    gtk_label_set_xalign(GTK_LABEL(app->data_path_label), 0.0f);
    gtk_label_set_selectable(GTK_LABEL(app->data_path_label), TRUE);
    add_css_class(app->data_path_label, "monospace");
    app->data_summary_label = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(app->data_summary_label), 0.0f);
    add_css_class(app->data_summary_label, "page-subtitle");
    gtk_box_pack_start(GTK_BOX(info_card), info_title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(info_card), app->data_path_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(info_card), app->data_summary_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page), info_card, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(page),
        make_tool_card("Export to CSV",
                       "Write all current student records to an RFC 4180 CSV spreadsheet.",
                       "Export CSV…", TRUE, G_CALLBACK(on_export_csv_clicked), app),
        FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page),
        make_tool_card("Import from CSV",
                       "Import records matching header ID,Name,Age,Course,GPA. Duplicates and invalid rows are skipped.",
                       "Import CSV…", FALSE, G_CALLBACK(on_import_csv_clicked), app),
        FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page),
        make_tool_card("Create Backup",
                       "Save a verified binary snapshot of the current database to a chosen location.",
                       "Backup…", FALSE, G_CALLBACK(on_backup_clicked), app),
        FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(page),
        make_tool_card("Restore Backup",
                       "Validate a V2 or legacy V1 backup file before replacing the active database.",
                       "Restore…", FALSE, G_CALLBACK(on_restore_clicked), app),
        FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(scroll), page);
    return scroll;
}

static void load_app_css(void) {
    GtkCssProvider *provider = gtk_css_provider_new();
    GError *error = NULL;
    if (!gtk_css_provider_load_from_data(provider, APP_CSS, -1, &error)) {
        if (error) {
            g_warning("CSS load error: %s", error->message);
            g_error_free(error);
        }
    } else {
        GdkScreen *screen = gdk_screen_get_default();
        if (screen) {
            gtk_style_context_add_provider_for_screen(
                screen,
                GTK_STYLE_PROVIDER(provider),
                GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        }
    }
    g_object_unref(provider);
}

void ui_activate_app(GtkApplication *gtk_app, const char *data_path) {
    AppState *app = (AppState *)calloc(1, sizeof(AppState));
    if (!app) {
        g_critical("Failed to allocate application state.");
        return;
    }
    app->store = (StudentStore *)calloc(1, sizeof(StudentStore));
    if (!app->store) {
        free(app);
        g_critical("Failed to allocate student store.");
        return;
    }
    student_store_init(app->store);
    app->sort_field = SORT_BY_ID;
    app->sort_ascending = true;

    const char *effective_path = (data_path && data_path[0] != '\0')
                                     ? data_path
                                     : STORAGE_DEFAULT_FILE;
    validation_safe_copy(app->data_path, sizeof(app->data_path), effective_path);

    load_app_css();

    app->window = gtk_application_window_new(gtk_app);
    gtk_window_set_default_size(GTK_WINDOW(app->window), 1020, 660);
    gtk_widget_set_size_request(app->window, 760, 500);
    g_object_set_data_full(G_OBJECT(app->window), "app-state", app, free_app_state);
    g_signal_connect(app->window, "key-press-event", G_CALLBACK(on_window_key_press), app);

    /* Header bar */
    app->header_bar = gtk_header_bar_new();
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(app->header_bar), TRUE);
    gtk_header_bar_set_title(GTK_HEADER_BAR(app->header_bar), "Student Management System");
    GtkWidget *hdr_add = gtk_button_new_with_label("+ Add Student");
    add_css_class(hdr_add, "primary-btn");
    g_signal_connect(hdr_add, "clicked", G_CALLBACK(on_quick_add_clicked), app);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(app->header_bar), hdr_add);
    gtk_window_set_titlebar(GTK_WINDOW(app->window), app->header_bar);

    /* Root horizontal split: sidebar + main area */
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

    GtkWidget *sidebar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    add_css_class(sidebar, "sidebar");
    gtk_widget_set_size_request(sidebar, 195, -1);

    GtkWidget *nav_heading = gtk_label_new("NAVIGATION");
    gtk_label_set_xalign(GTK_LABEL(nav_heading), 0.0f);
    add_css_class(nav_heading, "sidebar-heading");
    gtk_widget_set_margin_start(nav_heading, 20);
    gtk_widget_set_margin_top(nav_heading, 18);
    gtk_widget_set_margin_bottom(nav_heading, 4);
    gtk_box_pack_start(GTK_BOX(sidebar), nav_heading, FALSE, FALSE, 0);

    app->nav_list = gtk_list_box_new();
    add_css_class(app->nav_list, "nav-list");
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(app->nav_list), GTK_SELECTION_SINGLE);
    gtk_list_box_insert(GTK_LIST_BOX(app->nav_list), make_nav_row("Dashboard", "dashboard"), -1);
    gtk_list_box_insert(GTK_LIST_BOX(app->nav_list), make_nav_row("Students", "students"), -1);
    gtk_list_box_insert(GTK_LIST_BOX(app->nav_list), make_nav_row("Add Student", "add"), -1);
    gtk_list_box_insert(GTK_LIST_BOX(app->nav_list), make_nav_row("Data Tools", "tools"), -1);
    g_signal_connect(app->nav_list, "row-selected", G_CALLBACK(on_nav_row_selected), app);
    gtk_box_pack_start(GTK_BOX(sidebar), app->nav_list, TRUE, TRUE, 0);

    GtkWidget *ver_lbl = gtk_label_new("Local Storage • V2");
    gtk_label_set_xalign(GTK_LABEL(ver_lbl), 0.0f);
    add_css_class(ver_lbl, "field-hint");
    gtk_widget_set_margin_start(ver_lbl, 20);
    gtk_widget_set_margin_bottom(ver_lbl, 14);
    gtk_box_pack_end(GTK_BOX(sidebar), ver_lbl, FALSE, FALSE, 0);

    /* Main content column: notification banner + page stack */
    GtkWidget *main_col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    app->banner_revealer = gtk_revealer_new();
    gtk_revealer_set_transition_type(GTK_REVEALER(app->banner_revealer),
                                     GTK_REVEALER_TRANSITION_TYPE_SLIDE_DOWN);
    gtk_revealer_set_reveal_child(GTK_REVEALER(app->banner_revealer), FALSE);

    GtkWidget *banner_pad = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_margin_start(banner_pad, 24);
    gtk_widget_set_margin_end(banner_pad, 24);
    gtk_widget_set_margin_top(banner_pad, 14);

    app->banner_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    add_css_class(app->banner_box, "banner-info");
    app->banner_label = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(app->banner_label), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(app->banner_label), TRUE);
    GtkWidget *close_btn = gtk_button_new_with_label("×");
    gtk_button_set_relief(GTK_BUTTON(close_btn), GTK_RELIEF_NONE);
    g_signal_connect(close_btn, "clicked", G_CALLBACK(on_banner_close), app);
    gtk_box_pack_start(GTK_BOX(app->banner_box), app->banner_label, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(app->banner_box), close_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(banner_pad), app->banner_box, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(app->banner_revealer), banner_pad);

    app->content_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(app->content_stack),
                                  GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_stack_set_transition_duration(GTK_STACK(app->content_stack), 140);

    gtk_stack_add_named(GTK_STACK(app->content_stack), build_dashboard_page(app), "dashboard");
    gtk_stack_add_named(GTK_STACK(app->content_stack), build_students_page(app), "students");
    gtk_stack_add_named(GTK_STACK(app->content_stack), build_add_page(app), "add");
    gtk_stack_add_named(GTK_STACK(app->content_stack), build_tools_page(app), "tools");

    gtk_box_pack_start(GTK_BOX(main_col), app->banner_revealer, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(main_col), app->content_stack, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(root), sidebar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), main_col, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(app->window), root);

    /* Load persistent records */
    char load_err[256] = {0};
    StudentStatus load_st = storage_load(app->store, app->data_path, load_err, sizeof(load_err));
    refresh_all(app);
    switch_page(app, "dashboard");
    gtk_widget_show_all(app->window);

    if (load_st == STUDENT_STATUS_MIGRATED) {
        char msg[320];
        snprintf(msg, sizeof(msg),
                 "Migrated %zu legacy record%s to V2 format. Original backed up to %s.legacy.bak.",
                 app->store->count,
                 app->store->count == 1 ? "" : "s",
                 app->data_path);
        show_banner(app, "info", msg, false);
    } else if (load_st == STUDENT_ERR_CORRUPT || load_st == STUDENT_ERR_IO) {
        char msg[384];
        snprintf(msg, sizeof(msg),
                 "Could not load '%s': %s. Original file was left untouched.",
                 app->data_path, load_err);
        show_banner(app, "error", msg, false);
    }
}
