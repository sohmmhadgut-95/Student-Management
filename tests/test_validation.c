#include "validation.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_parse_id(void) {
    int id = 0;
    char err[128] = {0};

    assert(validation_parse_id("101", &id, err, sizeof(err)) == VALID_OK);
    assert(id == 101);

    assert(validation_parse_id("  42  ", &id, err, sizeof(err)) == VALID_OK);
    assert(id == 42);

    assert(validation_parse_id("2147483647", &id, err, sizeof(err)) == VALID_OK);
    assert(id == 2147483647);

    assert(validation_parse_id("", &id, err, sizeof(err)) == VALID_ERR_EMPTY);
    assert(validation_parse_id("   \t\n ", &id, err, sizeof(err)) == VALID_ERR_EMPTY);
    assert(validation_parse_id("0", &id, err, sizeof(err)) == VALID_ERR_OUT_OF_RANGE);
    assert(validation_parse_id("-5", &id, err, sizeof(err)) == VALID_ERR_OUT_OF_RANGE);
    assert(validation_parse_id("+10", &id, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
    assert(validation_parse_id("12abc", &id, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
    assert(validation_parse_id("abc", &id, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
    assert(validation_parse_id("12.3", &id, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
    assert(validation_parse_id("99999999999999999999", &id, err, sizeof(err)) == VALID_ERR_OUT_OF_RANGE);
    assert(validation_parse_id("2147483648", &id, err, sizeof(err)) == VALID_ERR_OUT_OF_RANGE);
    assert(validation_parse_id(NULL, &id, err, sizeof(err)) == VALID_ERR_NULL);
}

static void test_parse_age(void) {
    int age = 0;
    char err[128] = {0};

    assert(validation_parse_age("5", &age, err, sizeof(err)) == VALID_OK && age == 5);
    assert(validation_parse_age("21", &age, err, sizeof(err)) == VALID_OK && age == 21);
    assert(validation_parse_age(" 120 ", &age, err, sizeof(err)) == VALID_OK && age == 120);

    assert(validation_parse_age("", &age, err, sizeof(err)) == VALID_ERR_EMPTY);
    assert(validation_parse_age("0", &age, err, sizeof(err)) == VALID_ERR_OUT_OF_RANGE);
    assert(validation_parse_age("4", &age, err, sizeof(err)) == VALID_ERR_OUT_OF_RANGE);
    assert(validation_parse_age("121", &age, err, sizeof(err)) == VALID_ERR_OUT_OF_RANGE);
    assert(validation_parse_age("-20", &age, err, sizeof(err)) == VALID_ERR_OUT_OF_RANGE);
    assert(validation_parse_age("20.5", &age, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
    assert(validation_parse_age("twenty", &age, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
}

static void test_parse_gpa(void) {
    double gpa = 0.0;
    char err[128] = {0};

    assert(validation_parse_gpa("0", &gpa, err, sizeof(err)) == VALID_OK && gpa == 0.0);
    assert(validation_parse_gpa("0.0", &gpa, err, sizeof(err)) == VALID_OK && gpa == 0.0);
    assert(validation_parse_gpa("8.75", &gpa, err, sizeof(err)) == VALID_OK && fabs(gpa - 8.75) < 1e-9);
    assert(validation_parse_gpa(" 10.00 ", &gpa, err, sizeof(err)) == VALID_OK && fabs(gpa - 10.0) < 1e-9);
    assert(validation_parse_gpa(".5", &gpa, err, sizeof(err)) == VALID_OK && fabs(gpa - 0.5) < 1e-9);

    assert(validation_parse_gpa("", &gpa, err, sizeof(err)) == VALID_ERR_EMPTY);
    assert(validation_parse_gpa("   ", &gpa, err, sizeof(err)) == VALID_ERR_EMPTY);
    assert(validation_parse_gpa("-0.1", &gpa, err, sizeof(err)) == VALID_ERR_OUT_OF_RANGE);
    assert(validation_parse_gpa("10.01", &gpa, err, sizeof(err)) == VALID_ERR_OUT_OF_RANGE);
    assert(validation_parse_gpa("12", &gpa, err, sizeof(err)) == VALID_ERR_OUT_OF_RANGE);
    assert(validation_parse_gpa("nan", &gpa, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
    assert(validation_parse_gpa("inf", &gpa, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
    assert(validation_parse_gpa("0x1.0p2", &gpa, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
    assert(validation_parse_gpa("8.5e0", &gpa, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
    assert(validation_parse_gpa("8.5.1", &gpa, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
    assert(validation_parse_gpa("8.5abc", &gpa, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
    assert(validation_parse_gpa(".", &gpa, err, sizeof(err)) == VALID_ERR_INVALID_FORMAT);
}

static void test_text_fields(void) {
    char out[STUDENT_NAME_BUF_SIZE];
    char err[128] = {0};

    assert(validation_validate_name("  Aarav Sharma  ", out, sizeof(out), err, sizeof(err)) == VALID_OK);
    assert(strcmp(out, "Aarav Sharma") == 0);

    assert(validation_validate_name("", out, sizeof(out), err, sizeof(err)) == VALID_ERR_EMPTY);
    assert(validation_validate_name("   \t ", out, sizeof(out), err, sizeof(err)) == VALID_ERR_EMPTY);
    assert(validation_validate_name("Bad\nName", out, sizeof(out), err, sizeof(err)) == VALID_ERR_INVALID_CHAR);
    assert(validation_validate_name(NULL, out, sizeof(out), err, sizeof(err)) == VALID_ERR_NULL);

    char too_long[STUDENT_NAME_BUF_SIZE + 10];
    memset(too_long, 'A', sizeof(too_long) - 1);
    too_long[sizeof(too_long) - 1] = '\0';
    assert(validation_validate_name(too_long, out, sizeof(out), err, sizeof(err)) == VALID_ERR_TOO_LONG);

    char exact_max[STUDENT_NAME_BUF_SIZE];
    memset(exact_max, 'B', STUDENT_NAME_BUF_SIZE - 1);
    exact_max[STUDENT_NAME_BUF_SIZE - 1] = '\0';
    assert(validation_validate_name(exact_max, out, sizeof(out), err, sizeof(err)) == VALID_OK);
    assert(strlen(out) == STUDENT_NAME_BUF_SIZE - 1);

    assert(validation_validate_course("Computer Science", out, sizeof(out), err, sizeof(err)) == VALID_OK);
    assert(validation_validate_course("   ", out, sizeof(out), err, sizeof(err)) == VALID_ERR_EMPTY);

    /* Ensure safe_copy always terminates */
    char tiny[5];
    validation_safe_copy(tiny, sizeof(tiny), "ABCDEFGHI");
    assert(strcmp(tiny, "ABCD") == 0);
}

static void test_case_helpers(void) {
    assert(validation_contains_icase("Computer Science", "science"));
    assert(validation_contains_icase("Aarav Sharma", "RAV"));
    assert(!validation_contains_icase("Aarav Sharma", "xyz"));
    assert(validation_contains_icase("Anything", ""));
    assert(validation_equals_icase("Data Science", "data science"));
    assert(!validation_equals_icase("Data", "Data Science"));
}

int main(void) {
    test_parse_id();
    test_parse_age();
    test_parse_gpa();
    test_text_fields();
    test_case_helpers();
    printf("test_validation: all tests passed.\n");
    return 0;
}
