#ifndef STUDENT_MGMT_VALIDATION_H
#define STUDENT_MGMT_VALIDATION_H

#include <stdbool.h>
#include <stddef.h>

/* Validation constraints documented across the application and README. */
#define STUDENT_ID_MIN        1
#define STUDENT_ID_MAX        2147483647 /* INT_MAX */
#define STUDENT_AGE_MIN       5
#define STUDENT_AGE_MAX       120
#define STUDENT_GPA_MIN       0.0
#define STUDENT_GPA_MAX       10.0
#define STUDENT_NAME_BUF_SIZE 100
#define STUDENT_COURSE_BUF_SIZE 100

/**
 * Result codes returned by validation routines.
 */
typedef enum {
    VALID_OK = 0,
    VALID_ERR_NULL,
    VALID_ERR_EMPTY,
    VALID_ERR_TOO_LONG,
    VALID_ERR_INVALID_CHAR,
    VALID_ERR_INVALID_FORMAT,
    VALID_ERR_OUT_OF_RANGE
} ValidationResult;

/**
 * Copies src into dest, guaranteeing NUL termination when dest_size > 0.
 * Truncates safely if strlen(src) >= dest_size.
 */
void validation_safe_copy(char *dest, size_t dest_size, const char *src);

/**
 * Trims leading and trailing ASCII whitespace from input and copies into out.
 * Rejects NULL inputs, empty/whitespace-only strings, control characters, and
 * strings whose trimmed length does not fit in out_size (including NUL byte).
 */
ValidationResult validation_trim_copy(const char *input,
                                      char *out,
                                      size_t out_size,
                                      char *err_buf,
                                      size_t err_size);

/**
 * Parses and validates a strictly positive integer Student ID.
 * Rejects empty input, signs ('+' / '-'), non-digit characters, and overflow.
 */
ValidationResult validation_parse_id(const char *input,
                                     int *out_id,
                                     char *err_buf,
                                     size_t err_size);

/**
 * Parses and validates an integer student age within [STUDENT_AGE_MIN, STUDENT_AGE_MAX].
 */
ValidationResult validation_parse_age(const char *input,
                                      int *out_age,
                                      char *err_buf,
                                      size_t err_size);

/**
 * Parses and validates a floating-point GPA within [STUDENT_GPA_MIN, STUDENT_GPA_MAX].
 * Rejects NaN, Inf, hexadecimal floats, and trailing garbage. Uses '.' as decimal separator.
 */
ValidationResult validation_parse_gpa(const char *input,
                                      double *out_gpa,
                                      char *err_buf,
                                      size_t err_size);

/**
 * Validates and trims a student name.
 */
ValidationResult validation_validate_name(const char *input,
                                          char *out_name,
                                          size_t out_size,
                                          char *err_buf,
                                          size_t err_size);

/**
 * Validates and trims a course name.
 */
ValidationResult validation_validate_course(const char *input,
                                            char *out_course,
                                            size_t out_size,
                                            char *err_buf,
                                            size_t err_size);

/**
 * Validates all fields of a Student record at the model level.
 */
ValidationResult validation_validate_record(int id,
                                            const char *name,
                                            int age,
                                            const char *course,
                                            double gpa,
                                            char *err_buf,
                                            size_t err_size);

/**
 * Portable ASCII case-insensitive substring match.
 * Returns true if needle occurs within haystack (or needle is empty).
 */
bool validation_contains_icase(const char *haystack, const char *needle);

/**
 * Portable ASCII case-insensitive exact string comparison.
 */
bool validation_equals_icase(const char *a, const char *b);

#endif /* STUDENT_MGMT_VALIDATION_H */
