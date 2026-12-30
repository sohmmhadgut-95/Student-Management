#ifndef STUDENT_MGMT_STUDENT_H
#define STUDENT_MGMT_STUDENT_H

#include "validation.h"

#include <stdbool.h>
#include <stddef.h>

#define MAX_STUDENTS 1000
#define MAX_COURSE_STATS 64

/**
 * Status codes shared by model and storage modules.
 */
typedef enum {
    STUDENT_OK = 0,
    STUDENT_STATUS_MISSING,   /* File did not exist yet (not an error) */
    STUDENT_STATUS_MIGRATED,  /* Legacy V1 file migrated safely to V2 */
    STUDENT_ERR_INVALID_ARG,
    STUDENT_ERR_VALIDATION,
    STUDENT_ERR_DUPLICATE_ID,
    STUDENT_ERR_NOT_FOUND,
    STUDENT_ERR_CAPACITY,
    STUDENT_ERR_IO,
    STUDENT_ERR_CORRUPT
} StudentStatus;

/**
 * Single student record.
 */
typedef struct {
    int id;
    char name[STUDENT_NAME_BUF_SIZE];
    int age;
    char course[STUDENT_COURSE_BUF_SIZE];
    double gpa;
} Student;

/**
 * In-memory collection of student records.
 */
typedef struct {
    Student items[MAX_STUDENTS];
    size_t count;
} StudentStore;

/**
 * Fields supported by student_store_sort().
 */
typedef enum {
    SORT_BY_ID = 0,
    SORT_BY_NAME,
    SORT_BY_AGE,
    SORT_BY_COURSE,
    SORT_BY_GPA
} StudentSortField;

/**
 * Per-course count entry for dashboard analytics.
 */
typedef struct {
    char course[STUDENT_COURSE_BUF_SIZE];
    size_t count;
} CourseStat;

/**
 * Aggregate statistics calculated dynamically from live records.
 */
typedef struct {
    size_t total_students;
    size_t capacity;
    double average_gpa;
    double min_gpa;
    double max_gpa;
    size_t course_count;
    size_t unique_courses;
    CourseStat courses[MAX_COURSE_STATS];
} StudentStats;

const char *student_status_string(StudentStatus status);

void student_store_init(StudentStore *store);
void student_store_clear(StudentStore *store);

int student_store_find_index(const StudentStore *store, int id);
const Student *student_store_get(const StudentStore *store, int id);

StudentStatus student_store_add(StudentStore *store,
                                const Student *student,
                                char *err_buf,
                                size_t err_size);

StudentStatus student_store_update(StudentStore *store,
                                   int id,
                                   const char *name,
                                   int age,
                                   const char *course,
                                   double gpa,
                                   char *err_buf,
                                   size_t err_size);

StudentStatus student_store_delete(StudentStore *store,
                                   int id,
                                   char *err_buf,
                                   size_t err_size);

/**
 * Populates out_indices with indexes of records matching optional search query
 * (matches ID substring or case-insensitive name/course substring) and optional
 * course_filter (case-insensitive exact match; NULL or "" disables filter).
 * Returns total number of matched records (up to max_out written).
 */
size_t student_store_search(const StudentStore *store,
                            const char *query,
                            const char *course_filter,
                            size_t *out_indices,
                            size_t max_out);

void student_store_sort(StudentStore *store, StudentSortField field, bool ascending);

void student_store_compute_stats(const StudentStore *store, StudentStats *stats);

/**
 * Collects distinct course names present in store (sorted alphabetically, case-insensitive).
 * Returns total distinct count written (up to max_out).
 */
size_t student_store_list_courses(const StudentStore *store,
                                  char out_courses[][STUDENT_COURSE_BUF_SIZE],
                                  size_t max_out);

#endif /* STUDENT_MGMT_STUDENT_H */
