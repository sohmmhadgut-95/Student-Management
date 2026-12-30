#include "student.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 3, 4)))
#endif
static void set_error(char *err_buf, size_t err_size, const char *fmt, ...) {
    if (!err_buf || err_size == 0) {
        return;
    }
    va_list args;
    va_start(args, fmt);
    vsnprintf(err_buf, err_size, fmt, args);
    va_end(args);
}

static int compare_icase(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) {
            return ca - cb;
        }
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

const char *student_status_string(StudentStatus status) {
    switch (status) {
        case STUDENT_OK:               return "Success";
        case STUDENT_STATUS_MISSING:   return "No existing data file found";
        case STUDENT_STATUS_MIGRATED:  return "Legacy data file migrated successfully";
        case STUDENT_ERR_INVALID_ARG:  return "Invalid argument";
        case STUDENT_ERR_VALIDATION:   return "Validation failed";
        case STUDENT_ERR_DUPLICATE_ID: return "Student ID already exists";
        case STUDENT_ERR_NOT_FOUND:    return "Student not found";
        case STUDENT_ERR_CAPACITY:     return "Maximum student capacity reached";
        case STUDENT_ERR_IO:           return "File I/O error";
        case STUDENT_ERR_CORRUPT:      return "Data file is corrupted or unsupported";
        default:                       return "Unknown error";
    }
}

void student_store_init(StudentStore *store) {
    if (!store) {
        return;
    }
    memset(store, 0, sizeof(*store));
}

void student_store_clear(StudentStore *store) {
    student_store_init(store);
}

int student_store_find_index(const StudentStore *store, int id) {
    if (!store) {
        return -1;
    }
    for (size_t i = 0; i < store->count; i++) {
        if (store->items[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

const Student *student_store_get(const StudentStore *store, int id) {
    int idx = student_store_find_index(store, id);
    if (idx < 0) {
        return NULL;
    }
    return &store->items[idx];
}

StudentStatus student_store_add(StudentStore *store,
                                const Student *student,
                                char *err_buf,
                                size_t err_size) {
    if (!store || !student) {
        set_error(err_buf, err_size, "Internal error: invalid student reference.");
        return STUDENT_ERR_INVALID_ARG;
    }

    if (store->count >= MAX_STUDENTS) {
        set_error(err_buf, err_size,
                  "Cannot add student: maximum capacity of %d records reached.",
                  MAX_STUDENTS);
        return STUDENT_ERR_CAPACITY;
    }

    Student clean;
    memset(&clean, 0, sizeof(clean));
    clean.id = student->id;
    clean.age = student->age;
    clean.gpa = (student->gpa == 0.0) ? 0.0 : student->gpa;

    char v_err[256] = {0};
    if (validation_validate_name(student->name, clean.name, sizeof(clean.name),
                                 v_err, sizeof(v_err)) != VALID_OK ||
        validation_validate_course(student->course, clean.course, sizeof(clean.course),
                                   v_err, sizeof(v_err)) != VALID_OK ||
        validation_validate_record(clean.id, clean.name, clean.age,
                                   clean.course, clean.gpa,
                                   v_err, sizeof(v_err)) != VALID_OK) {
        set_error(err_buf, err_size, "%s", v_err);
        return STUDENT_ERR_VALIDATION;
    }

    if (student_store_find_index(store, clean.id) >= 0) {
        set_error(err_buf, err_size,
                  "Student ID %d already exists.", clean.id);
        return STUDENT_ERR_DUPLICATE_ID;
    }

    store->items[store->count] = clean;
    store->count++;
    return STUDENT_OK;
}

StudentStatus student_store_update(StudentStore *store,
                                   int id,
                                   const char *name,
                                   int age,
                                   const char *course,
                                   double gpa,
                                   char *err_buf,
                                   size_t err_size) {
    if (!store) {
        set_error(err_buf, err_size, "Internal error: invalid store reference.");
        return STUDENT_ERR_INVALID_ARG;
    }

    int idx = student_store_find_index(store, id);
    if (idx < 0) {
        set_error(err_buf, err_size, "No student found with ID %d.", id);
        return STUDENT_ERR_NOT_FOUND;
    }

    /* Validate completely into a temporary copy before mutating existing record. */
    Student updated;
    memset(&updated, 0, sizeof(updated));
    updated.id = id;
    updated.age = age;
    updated.gpa = (gpa == 0.0) ? 0.0 : gpa;

    char v_err[256] = {0};
    if (validation_validate_name(name, updated.name, sizeof(updated.name),
                                 v_err, sizeof(v_err)) != VALID_OK ||
        validation_validate_course(course, updated.course, sizeof(updated.course),
                                   v_err, sizeof(v_err)) != VALID_OK ||
        validation_validate_record(updated.id, updated.name, updated.age,
                                   updated.course, updated.gpa,
                                   v_err, sizeof(v_err)) != VALID_OK) {
        set_error(err_buf, err_size, "%s", v_err);
        return STUDENT_ERR_VALIDATION;
    }

    store->items[idx] = updated;
    return STUDENT_OK;
}

StudentStatus student_store_delete(StudentStore *store,
                                   int id,
                                   char *err_buf,
                                   size_t err_size) {
    if (!store) {
        set_error(err_buf, err_size, "Internal error: invalid store reference.");
        return STUDENT_ERR_INVALID_ARG;
    }

    int idx = student_store_find_index(store, id);
    if (idx < 0) {
        set_error(err_buf, err_size, "No student found with ID %d.", id);
        return STUDENT_ERR_NOT_FOUND;
    }

    size_t u_idx = (size_t)idx;
    if (u_idx < store->count - 1) {
        memmove(&store->items[u_idx],
                &store->items[u_idx + 1],
                (store->count - u_idx - 1) * sizeof(Student));
    }
    store->count--;
    memset(&store->items[store->count], 0, sizeof(Student));
    return STUDENT_OK;
}

size_t student_store_search(const StudentStore *store,
                            const char *query,
                            const char *course_filter,
                            size_t *out_indices,
                            size_t max_out) {
    if (!store) {
        return 0;
    }

    /* Trim query locally without failing on empty query. */
    const char *q_start = "";
    size_t q_len = 0;
    if (query) {
        while (*query != '\0' && isspace((unsigned char)*query)) {
            query++;
        }
        q_start = query;
        q_len = strlen(q_start);
        while (q_len > 0 && isspace((unsigned char)q_start[q_len - 1])) {
            q_len--;
        }
    }

    char trimmed_query[STUDENT_NAME_BUF_SIZE];
    if (q_len >= sizeof(trimmed_query)) {
        q_len = sizeof(trimmed_query) - 1;
    }
    if (q_len > 0) {
        memcpy(trimmed_query, q_start, q_len);
    }
    trimmed_query[q_len] = '\0';

    bool has_course_filter = (course_filter && course_filter[0] != '\0');
    size_t matched = 0;

    for (size_t i = 0; i < store->count; i++) {
        const Student *s = &store->items[i];

        if (has_course_filter && !validation_equals_icase(s->course, course_filter)) {
            continue;
        }

        if (trimmed_query[0] != '\0') {
            char id_buf[32];
            snprintf(id_buf, sizeof(id_buf), "%d", s->id);
            bool hit = validation_contains_icase(id_buf, trimmed_query) ||
                       validation_contains_icase(s->name, trimmed_query) ||
                       validation_contains_icase(s->course, trimmed_query);
            if (!hit) {
                continue;
            }
        }

        if (out_indices && matched < max_out) {
            out_indices[matched] = i;
        }
        matched++;
    }

    return matched;
}

static int compare_students(const Student *a, const Student *b, StudentSortField field) {
    int cmp = 0;
    switch (field) {
        case SORT_BY_ID:
            cmp = (a->id > b->id) - (a->id < b->id);
            break;
        case SORT_BY_NAME:
            cmp = compare_icase(a->name, b->name);
            break;
        case SORT_BY_AGE:
            cmp = (a->age > b->age) - (a->age < b->age);
            break;
        case SORT_BY_COURSE:
            cmp = compare_icase(a->course, b->course);
            break;
        case SORT_BY_GPA:
            if (a->gpa < b->gpa) {
                cmp = -1;
            } else if (a->gpa > b->gpa) {
                cmp = 1;
            } else {
                cmp = 0;
            }
            break;
        default:
            cmp = (a->id > b->id) - (a->id < b->id);
            break;
    }
    if (cmp == 0) {
        /* Stable tie-breaker by student ID */
        cmp = (a->id > b->id) - (a->id < b->id);
    }
    return cmp;
}

void student_store_sort(StudentStore *store, StudentSortField field, bool ascending) {
    if (!store || store->count < 2) {
        return;
    }
    /* Insertion sort is fast and deterministic for <= 1000 records. */
    for (size_t i = 1; i < store->count; i++) {
        Student key = store->items[i];
        size_t j = i;
        while (j > 0) {
            int cmp = compare_students(&store->items[j - 1], &key, field);
            bool swap = ascending ? (cmp > 0) : (cmp < 0);
            if (!swap) {
                break;
            }
            store->items[j] = store->items[j - 1];
            j--;
        }
        store->items[j] = key;
    }
}

static int compare_course_stats_desc(const void *a, const void *b) {
    const CourseStat *ca = (const CourseStat *)a;
    const CourseStat *cb = (const CourseStat *)b;
    if (ca->count != cb->count) {
        return (cb->count > ca->count) ? 1 : -1;
    }
    return compare_icase(ca->course, cb->course);
}

void student_store_compute_stats(const StudentStore *store, StudentStats *stats) {
    if (!stats) {
        return;
    }
    memset(stats, 0, sizeof(*stats));
    stats->capacity = MAX_STUDENTS;

    if (!store || store->count == 0) {
        return;
    }

    double sum = 0.0;
    double min_gpa = store->items[0].gpa;
    double max_gpa = store->items[0].gpa;

    for (size_t i = 0; i < store->count; i++) {
        const Student *s = &store->items[i];
        sum += s->gpa;
        if (s->gpa < min_gpa) {
            min_gpa = s->gpa;
        }
        if (s->gpa > max_gpa) {
            max_gpa = s->gpa;
        }

        bool found = false;
        for (size_t j = 0; j < stats->course_count; j++) {
            if (validation_equals_icase(stats->courses[j].course, s->course)) {
                stats->courses[j].count++;
                found = true;
                break;
            }
        }
        if (!found) {
            stats->unique_courses++;
            if (stats->course_count < MAX_COURSE_STATS) {
                validation_safe_copy(stats->courses[stats->course_count].course,
                                     sizeof(stats->courses[0].course),
                                     s->course);
                stats->courses[stats->course_count].count = 1;
                stats->course_count++;
            }
        }
    }

    stats->total_students = store->count;
    stats->average_gpa = sum / (double)store->count;
    stats->min_gpa = min_gpa;
    stats->max_gpa = max_gpa;

    if (stats->course_count > 1) {
        qsort(stats->courses, stats->course_count, sizeof(CourseStat),
              compare_course_stats_desc);
    }
}

static int compare_course_names(const void *a, const void *b) {
    return compare_icase((const char *)a, (const char *)b);
}

size_t student_store_list_courses(const StudentStore *store,
                                  char out_courses[][STUDENT_COURSE_BUF_SIZE],
                                  size_t max_out) {
    if (!store || !out_courses || max_out == 0) {
        return 0;
    }

    size_t count = 0;
    for (size_t i = 0; i < store->count; i++) {
        const char *course = store->items[i].course;
        bool exists = false;
        for (size_t j = 0; j < count; j++) {
            if (validation_equals_icase(out_courses[j], course)) {
                exists = true;
                break;
            }
        }
        if (!exists && count < max_out) {
            validation_safe_copy(out_courses[count], STUDENT_COURSE_BUF_SIZE, course);
            count++;
        }
    }

    if (count > 1) {
        qsort(out_courses, count, STUDENT_COURSE_BUF_SIZE, compare_course_names);
    }
    return count;
}
