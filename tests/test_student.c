#include "student.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Student make_student(int id, const char *name, int age, const char *course, double gpa) {
    Student s;
    memset(&s, 0, sizeof(s));
    s.id = id;
    validation_safe_copy(s.name, sizeof(s.name), name);
    s.age = age;
    validation_safe_copy(s.course, sizeof(s.course), course);
    s.gpa = gpa;
    return s;
}

static void test_crud_and_duplicates(void) {
    StudentStore *store = (StudentStore *)calloc(1, sizeof(StudentStore));
    assert(store != NULL);
    student_store_init(store);

    char err[256] = {0};
    Student s1 = make_student(101, "Aarav Sharma", 20, "Computer Science", 8.75);
    Student s2 = make_student(102, "Diya Patel", 21, "Data Science", 9.20);
    Student dup = make_student(101, "Duplicate", 19, "Math", 7.00);
    Student bad = make_student(-1, "Bad ID", 20, "Physics", 7.50);

    assert(student_store_add(store, &s1, err, sizeof(err)) == STUDENT_OK);
    assert(student_store_add(store, &s2, err, sizeof(err)) == STUDENT_OK);
    assert(store->count == 2);

    assert(student_store_add(store, &dup, err, sizeof(err)) == STUDENT_ERR_DUPLICATE_ID);
    assert(student_store_add(store, &bad, err, sizeof(err)) == STUDENT_ERR_VALIDATION);
    assert(store->count == 2);

    /* Search existing & missing */
    assert(student_store_find_index(store, 101) == 0);
    assert(student_store_find_index(store, 999) == -1);
    const Student *found = student_store_get(store, 102);
    assert(found != NULL && strcmp(found->name, "Diya Patel") == 0);
    assert(student_store_get(store, 999) == NULL);

    /* Update valid & invalid (must preserve original on invalid update) */
    assert(student_store_update(store, 101, "", 20, "Computer Science", 8.5,
                                err, sizeof(err)) == STUDENT_ERR_VALIDATION);
    assert(student_store_update(store, 101, "Aarav Sharma", 20, "CS", 12.0,
                                err, sizeof(err)) == STUDENT_ERR_VALIDATION);
    assert(strcmp(student_store_get(store, 101)->name, "Aarav Sharma") == 0);
    assert(fabs(student_store_get(store, 101)->gpa - 8.75) < 1e-9);

    assert(student_store_update(store, 101, "Aarav K. Sharma", 21, "AI & ML", 9.10,
                                err, sizeof(err)) == STUDENT_OK);
    assert(strcmp(student_store_get(store, 101)->course, "AI & ML") == 0);
    assert(fabs(student_store_get(store, 101)->gpa - 9.10) < 1e-9);

    assert(student_store_update(store, 999, "Nobody", 20, "CS", 5.0,
                                err, sizeof(err)) == STUDENT_ERR_NOT_FOUND);

    /* Delete existing & missing */
    assert(student_store_delete(store, 999, err, sizeof(err)) == STUDENT_ERR_NOT_FOUND);
    assert(student_store_delete(store, 101, err, sizeof(err)) == STUDENT_OK);
    assert(store->count == 1);
    assert(student_store_find_index(store, 101) == -1);
    assert(student_store_find_index(store, 102) == 0);

    free(store);
}

static void test_search_sort_stats(void) {
    StudentStore *store = (StudentStore *)calloc(1, sizeof(StudentStore));
    assert(store != NULL);
    student_store_init(store);

    Student a = make_student(30, "Zoya Khan", 22, "Computer Science", 8.0);
    Student b = make_student(10, "Aarav Mehta", 19, "Mathematics", 9.5);
    Student c = make_student(20, "Rohan Verma", 20, "Computer Science", 7.5);
    assert(student_store_add(store, &a, NULL, 0) == STUDENT_OK);
    assert(student_store_add(store, &b, NULL, 0) == STUDENT_OK);
    assert(student_store_add(store, &c, NULL, 0) == STUDENT_OK);

    size_t idx[10];
    assert(student_store_search(store, "verma", NULL, idx, 10) == 1);
    assert(store->items[idx[0]].id == 20);
    assert(student_store_search(store, "10", NULL, idx, 10) == 1);
    assert(store->items[idx[0]].id == 10);
    assert(student_store_search(store, NULL, "computer science", idx, 10) == 2);
    assert(student_store_search(store, "zoya", "Mathematics", idx, 10) == 0);

    student_store_sort(store, SORT_BY_ID, true);
    assert(store->items[0].id == 10 && store->items[1].id == 20 && store->items[2].id == 30);

    student_store_sort(store, SORT_BY_GPA, false);
    assert(store->items[0].id == 10 && store->items[1].id == 30 && store->items[2].id == 20);

    StudentStats stats;
    student_store_compute_stats(store, &stats);
    assert(stats.total_students == 3);
    assert(stats.capacity == MAX_STUDENTS);
    assert(stats.unique_courses == 2);
    assert(fabs(stats.average_gpa - (25.0 / 3.0)) < 1e-6);
    assert(fabs(stats.min_gpa - 7.5) < 1e-9);
    assert(fabs(stats.max_gpa - 9.5) < 1e-9);
    assert(strcmp(stats.courses[0].course, "Computer Science") == 0);
    assert(stats.courses[0].count == 2);

    free(store);
}

static void test_capacity_limit(void) {
    StudentStore *store = (StudentStore *)calloc(1, sizeof(StudentStore));
    assert(store != NULL);
    student_store_init(store);

    for (int i = 1; i <= MAX_STUDENTS; i++) {
        Student s = make_student(i, "Student", 20, "Engineering", 8.0);
        assert(student_store_add(store, &s, NULL, 0) == STUDENT_OK);
    }
    assert(store->count == MAX_STUDENTS);

    Student overflow = make_student(MAX_STUDENTS + 1, "Extra", 20, "Engineering", 8.0);
    assert(student_store_add(store, &overflow, NULL, 0) == STUDENT_ERR_CAPACITY);

    free(store);
}

int main(void) {
    test_crud_and_duplicates();
    test_search_sort_stats();
    test_capacity_limit();
    printf("test_student: all tests passed.\n");
    return 0;
}
