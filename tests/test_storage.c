#include "storage.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    int id;
    char name[STORAGE_LEGACY_NAME_SIZE];
    int age;
    char course[STORAGE_LEGACY_COURSE_SIZE];
    float gpa;
} LegacyStudentRecord;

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

static void cleanup_paths(void) {
    unlink("tmp_test_store.dat");
    unlink("tmp_test_store.dat.bak");
    unlink("tmp_test_store.dat.legacy.bak");
    unlink("tmp_test_missing.dat");
    unlink("tmp_test_corrupt.dat");
    unlink("tmp_test_backup.dat");
    unlink("tmp_test_export.csv");
}

static void test_missing_file(void) {
    StudentStore *store = (StudentStore *)calloc(1, sizeof(StudentStore));
    assert(store != NULL);
    unlink("tmp_test_missing.dat");
    char err[256] = {0};
    assert(storage_load(store, "tmp_test_missing.dat", err, sizeof(err)) == STUDENT_STATUS_MISSING);
    assert(store->count == 0);
    free(store);
}

static void test_save_load_roundtrip(void) {
    StudentStore *out = (StudentStore *)calloc(1, sizeof(StudentStore));
    StudentStore *in = (StudentStore *)calloc(1, sizeof(StudentStore));
    assert(out && in);
    student_store_init(out);

    Student s1 = make_student(1, "Aarav Sharma", 20, "Computer Science", 8.85);
    Student s2 = make_student(2, "Meera Nair", 22, "Electronics, Embedded", 9.40);
    assert(student_store_add(out, &s1, NULL, 0) == STUDENT_OK);
    assert(student_store_add(out, &s2, NULL, 0) == STUDENT_OK);

    char err[256] = {0};
    assert(storage_save(out, "tmp_test_store.dat", err, sizeof(err)) == STUDENT_OK);

    assert(storage_load(in, "tmp_test_store.dat", err, sizeof(err)) == STUDENT_OK);
    assert(in->count == 2);
    assert(in->items[0].id == 1 && strcmp(in->items[0].name, "Aarav Sharma") == 0);
    assert(fabs(in->items[0].gpa - 8.85) < 1e-9);
    assert(in->items[1].id == 2 && strcmp(in->items[1].course, "Electronics, Embedded") == 0);

    /* Second save should create a .bak file */
    assert(student_store_delete(out, 1, NULL, 0) == STUDENT_OK);
    assert(storage_save(out, "tmp_test_store.dat", err, sizeof(err)) == STUDENT_OK);
    assert(access("tmp_test_store.dat.bak", F_OK) == 0);

    free(out);
    free(in);
}

static void test_corrupt_files(void) {
    StudentStore *store = (StudentStore *)calloc(1, sizeof(StudentStore));
    assert(store != NULL);
    char err[256] = {0};

    /* 1. Empty file */
    FILE *f = fopen("tmp_test_corrupt.dat", "wb");
    assert(f != NULL);
    fclose(f);
    assert(storage_load(store, "tmp_test_corrupt.dat", err, sizeof(err)) == STUDENT_ERR_CORRUPT);

    /* 2. Garbage bytes */
    f = fopen("tmp_test_corrupt.dat", "wb");
    assert(f != NULL);
    const char *junk = "not a student database file";
    fwrite(junk, 1, strlen(junk), f);
    fclose(f);
    assert(storage_load(store, "tmp_test_corrupt.dat", err, sizeof(err)) == STUDENT_ERR_CORRUPT);

    /* 3. Valid V2 file with a single flipped payload byte (CRC mismatch) */
    Student s = make_student(42, "Integrity Test", 19, "Physics", 9.0);
    student_store_init(store);
    assert(student_store_add(store, &s, NULL, 0) == STUDENT_OK);
    assert(storage_save(store, "tmp_test_corrupt.dat", err, sizeof(err)) == STUDENT_OK);

    f = fopen("tmp_test_corrupt.dat", "r+b");
    assert(f != NULL);
    assert(fseek(f, (long)STORAGE_HEADER_SIZE + 5, SEEK_SET) == 0);
    int c = fgetc(f);
    assert(c != EOF);
    assert(fseek(f, (long)STORAGE_HEADER_SIZE + 5, SEEK_SET) == 0);
    fputc(c ^ 0xFF, f);
    fclose(f);

    StudentStore *check = (StudentStore *)calloc(1, sizeof(StudentStore));
    assert(check != NULL);
    assert(storage_load(check, "tmp_test_corrupt.dat", err, sizeof(err)) == STUDENT_ERR_CORRUPT);
    assert(check->count == 0);

    free(store);
    free(check);
}

static void test_legacy_migration(void) {
    cleanup_paths();
    int count = 2;
    LegacyStudentRecord recs[2];
    memset(recs, 0, sizeof(recs));
    recs[0].id = 7;
    strncpy(recs[0].name, "Legacy One", sizeof(recs[0].name) - 1);
    recs[0].age = 20;
    strncpy(recs[0].course, "Computer Science", sizeof(recs[0].course) - 1);
    recs[0].gpa = 8.5f;

    recs[1].id = 8;
    strncpy(recs[1].name, "Legacy Two", sizeof(recs[1].name) - 1);
    recs[1].age = 21;
    strncpy(recs[1].course, "Math", sizeof(recs[1].course) - 1);
    recs[1].gpa = 9.0f;

    FILE *f = fopen("tmp_test_store.dat", "wb");
    assert(f != NULL);
    assert(fwrite(&count, sizeof(count), 1, f) == 1);
    assert(fwrite(recs, sizeof(LegacyStudentRecord), 2, f) == 2);
    fclose(f);

    StudentStore *store = (StudentStore *)calloc(1, sizeof(StudentStore));
    assert(store != NULL);
    char err[256] = {0};
    assert(storage_load(store, "tmp_test_store.dat", err, sizeof(err)) == STUDENT_STATUS_MIGRATED);
    assert(store->count == 2);
    assert(store->items[0].id == 7 && strcmp(store->items[0].name, "Legacy One") == 0);
    assert(access("tmp_test_store.dat.legacy.bak", F_OK) == 0);

    /* Next load must recognize migrated V2 format cleanly */
    StudentStore *reload = (StudentStore *)calloc(1, sizeof(StudentStore));
    assert(reload != NULL);
    assert(storage_load(reload, "tmp_test_store.dat", err, sizeof(err)) == STUDENT_OK);
    assert(reload->count == 2);

    free(store);
    free(reload);
}

static void test_backup_restore_and_csv(void) {
    cleanup_paths();
    StudentStore *store = (StudentStore *)calloc(1, sizeof(StudentStore));
    StudentStore *restored = (StudentStore *)calloc(1, sizeof(StudentStore));
    StudentStore *csv_in = (StudentStore *)calloc(1, sizeof(StudentStore));
    assert(store && restored && csv_in);

    student_store_init(store);
    Student s1 = make_student(10, "Aarav \"A\" Sharma", 20, "CS, AI", 9.15);
    Student s2 = make_student(11, "Priya Joshi", 22, "Biology", 8.25);
    assert(student_store_add(store, &s1, NULL, 0) == STUDENT_OK);
    assert(student_store_add(store, &s2, NULL, 0) == STUDENT_OK);

    char err[256] = {0};
    assert(storage_save(store, "tmp_test_store.dat", err, sizeof(err)) == STUDENT_OK);
    assert(storage_backup("tmp_test_store.dat", "tmp_test_backup.dat", err, sizeof(err)) == STUDENT_OK);
    assert(storage_restore(restored, "tmp_test_backup.dat", "tmp_test_store.dat", err, sizeof(err)) == STUDENT_OK);
    assert(restored->count == 2);

    assert(storage_export_csv(store, "tmp_test_export.csv", err, sizeof(err)) == STUDENT_OK);

    /* Append one invalid row and one duplicate row to verify CSV import filtering */
    FILE *f = fopen("tmp_test_export.csv", "a");
    assert(f != NULL);
    fprintf(f, "10,Dup Student,20,CS,8.0\n");
    fprintf(f, "bad,Bad Student,20,CS,8.0\n");
    fprintf(f, "12,New Student,23,Chemistry,7.90\n");
    fclose(f);

    student_store_init(csv_in);
    size_t added = 0, skipped = 0;
    assert(storage_import_csv(csv_in, "tmp_test_export.csv", &added, &skipped, err, sizeof(err)) == STUDENT_OK);
    assert(added == 3);
    assert(skipped == 2);
    assert(strcmp(csv_in->items[0].name, "Aarav \"A\" Sharma") == 0);
    assert(strcmp(csv_in->items[0].course, "CS, AI") == 0);

    free(store);
    free(restored);
    free(csv_in);
}

int main(void) {
    cleanup_paths();
    test_missing_file();
    test_save_load_roundtrip();
    test_corrupt_files();
    test_legacy_migration();
    test_backup_restore_and_csv();
    cleanup_paths();
    printf("test_storage: all tests passed.\n");
    return 0;
}
