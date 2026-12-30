#include "validation.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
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

static bool is_ascii_space(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

static void trim_bounds(const char *input, const char **out_start, const char **out_end) {
    const char *start = input;
    while (*start != '\0' && is_ascii_space((unsigned char)*start)) {
        start++;
    }
    const char *end = start + strlen(start);
    while (end > start && is_ascii_space((unsigned char)*(end - 1))) {
        end--;
    }
    *out_start = start;
    *out_end = end;
}

static bool is_digits_only(const char *start, const char *end) {
    if (start >= end) {
        return false;
    }
    for (const char *p = start; p < end; p++) {
        if (!isdigit((unsigned char)*p)) {
            return false;
        }
    }
    return true;
}

void validation_safe_copy(char *dest, size_t dest_size, const char *src) {
    if (!dest || dest_size == 0) {
        return;
    }
    if (!src) {
        dest[0] = '\0';
        return;
    }
    size_t len = strnlen(src, dest_size - 1);
    if (len > 0) {
        memcpy(dest, src, len);
    }
    dest[len] = '\0';
}

static ValidationResult validate_text_field(const char *input,
                                            const char *field_label,
                                            char *out,
                                            size_t out_size,
                                            char *err_buf,
                                            size_t err_size) {
    if (!input || !out || out_size == 0) {
        set_error(err_buf, err_size, "%s cannot be empty.", field_label);
        return VALID_ERR_NULL;
    }

    const char *start = NULL;
    const char *end = NULL;
    trim_bounds(input, &start, &end);

    size_t len = (size_t)(end - start);
    if (len == 0) {
        out[0] = '\0';
        set_error(err_buf, err_size, "%s cannot be empty or whitespace only.", field_label);
        return VALID_ERR_EMPTY;
    }

    if (len >= out_size) {
        out[0] = '\0';
        set_error(err_buf, err_size,
                  "%s is too long (maximum %zu characters).",
                  field_label, out_size - 1);
        return VALID_ERR_TOO_LONG;
    }

    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)start[i];
        if (c < 32 || c == 127) {
            out[0] = '\0';
            set_error(err_buf, err_size,
                      "%s contains invalid control characters.",
                      field_label);
            return VALID_ERR_INVALID_CHAR;
        }
    }

    memcpy(out, start, len);
    out[len] = '\0';
    return VALID_OK;
}

ValidationResult validation_trim_copy(const char *input,
                                      char *out,
                                      size_t out_size,
                                      char *err_buf,
                                      size_t err_size) {
    return validate_text_field(input, "Field", out, out_size, err_buf, err_size);
}

ValidationResult validation_parse_id(const char *input,
                                     int *out_id,
                                     char *err_buf,
                                     size_t err_size) {
    if (!input || !out_id) {
        set_error(err_buf, err_size, "Student ID cannot be empty.");
        return VALID_ERR_NULL;
    }

    const char *start = NULL;
    const char *end = NULL;
    trim_bounds(input, &start, &end);

    if (start == end) {
        set_error(err_buf, err_size, "Student ID is required.");
        return VALID_ERR_EMPTY;
    }

    if (*start == '-') {
        set_error(err_buf, err_size, "Student ID must be a positive whole number.");
        return VALID_ERR_OUT_OF_RANGE;
    }

    if (!is_digits_only(start, end)) {
        set_error(err_buf, err_size, "Student ID must contain digits only.");
        return VALID_ERR_INVALID_FORMAT;
    }

    size_t len = (size_t)(end - start);
    if (len >= 32) {
        set_error(err_buf, err_size,
                  "Student ID must be between %d and %d.",
                  STUDENT_ID_MIN, STUDENT_ID_MAX);
        return VALID_ERR_OUT_OF_RANGE;
    }

    char buf[32];
    memcpy(buf, start, len);
    buf[len] = '\0';

    errno = 0;
    char *parse_end = NULL;
    long val = strtol(buf, &parse_end, 10);
    if (errno == ERANGE || parse_end != buf + len ||
        val < STUDENT_ID_MIN || val > STUDENT_ID_MAX) {
        set_error(err_buf, err_size,
                  "Student ID must be between %d and %d.",
                  STUDENT_ID_MIN, STUDENT_ID_MAX);
        return VALID_ERR_OUT_OF_RANGE;
    }

    *out_id = (int)val;
    return VALID_OK;
}

ValidationResult validation_parse_age(const char *input,
                                      int *out_age,
                                      char *err_buf,
                                      size_t err_size) {
    if (!input || !out_age) {
        set_error(err_buf, err_size, "Age cannot be empty.");
        return VALID_ERR_NULL;
    }

    const char *start = NULL;
    const char *end = NULL;
    trim_bounds(input, &start, &end);

    if (start == end) {
        set_error(err_buf, err_size, "Age is required.");
        return VALID_ERR_EMPTY;
    }

    if (*start == '-') {
        set_error(err_buf, err_size,
                  "Age must be between %d and %d.",
                  STUDENT_AGE_MIN, STUDENT_AGE_MAX);
        return VALID_ERR_OUT_OF_RANGE;
    }

    if (!is_digits_only(start, end)) {
        set_error(err_buf, err_size, "Age must be a valid whole number.");
        return VALID_ERR_INVALID_FORMAT;
    }

    size_t len = (size_t)(end - start);
    if (len >= 16) {
        set_error(err_buf, err_size,
                  "Age must be between %d and %d.",
                  STUDENT_AGE_MIN, STUDENT_AGE_MAX);
        return VALID_ERR_OUT_OF_RANGE;
    }

    char buf[16];
    memcpy(buf, start, len);
    buf[len] = '\0';

    errno = 0;
    char *parse_end = NULL;
    long val = strtol(buf, &parse_end, 10);
    if (errno == ERANGE || parse_end != buf + len ||
        val < STUDENT_AGE_MIN || val > STUDENT_AGE_MAX) {
        set_error(err_buf, err_size,
                  "Age must be between %d and %d.",
                  STUDENT_AGE_MIN, STUDENT_AGE_MAX);
        return VALID_ERR_OUT_OF_RANGE;
    }

    *out_age = (int)val;
    return VALID_OK;
}

ValidationResult validation_parse_gpa(const char *input,
                                      double *out_gpa,
                                      char *err_buf,
                                      size_t err_size) {
    if (!input || !out_gpa) {
        set_error(err_buf, err_size, "GPA cannot be empty.");
        return VALID_ERR_NULL;
    }

    const char *start = NULL;
    const char *end = NULL;
    trim_bounds(input, &start, &end);

    if (start == end) {
        set_error(err_buf, err_size, "GPA is required.");
        return VALID_ERR_EMPTY;
    }

    size_t len = (size_t)(end - start);
    if (len >= 64) {
        set_error(err_buf, err_size, "GPA input is too long.");
        return VALID_ERR_TOO_LONG;
    }

    /* Strictly accept unsigned/signed decimal notation only (no hex floats, inf, nan, exponents). */
    bool has_digit = false;
    bool has_dot = false;
    bool is_negative = false;
    const char *p = start;

    if (*p == '-') {
        is_negative = true;
        p++;
    } else if (*p == '+') {
        p++;
    }

    for (; p < end; p++) {
        if (isdigit((unsigned char)*p)) {
            has_digit = true;
        } else if (*p == '.' && !has_dot) {
            has_dot = true;
        } else {
            set_error(err_buf, err_size,
                      "GPA must be a decimal number between %.1f and %.1f.",
                      STUDENT_GPA_MIN, STUDENT_GPA_MAX);
            return VALID_ERR_INVALID_FORMAT;
        }
    }

    if (!has_digit) {
        set_error(err_buf, err_size,
                  "GPA must be a decimal number between %.1f and %.1f.",
                  STUDENT_GPA_MIN, STUDENT_GPA_MAX);
        return VALID_ERR_INVALID_FORMAT;
    }

    if (is_negative) {
        set_error(err_buf, err_size,
                  "GPA must be between %.1f and %.1f.",
                  STUDENT_GPA_MIN, STUDENT_GPA_MAX);
        return VALID_ERR_OUT_OF_RANGE;
    }

    char buf[64];
    memcpy(buf, start, len);
    buf[len] = '\0';

    errno = 0;
    char *parse_end = NULL;
    double val = strtod(buf, &parse_end);
    if (errno == ERANGE || parse_end != buf + len || !isfinite(val)) {
        set_error(err_buf, err_size,
                  "GPA must be a finite number between %.1f and %.1f.",
                  STUDENT_GPA_MIN, STUDENT_GPA_MAX);
        return VALID_ERR_OUT_OF_RANGE;
    }

    if (val < STUDENT_GPA_MIN || val > STUDENT_GPA_MAX) {
        set_error(err_buf, err_size,
                  "GPA must be between %.1f and %.1f.",
                  STUDENT_GPA_MIN, STUDENT_GPA_MAX);
        return VALID_ERR_OUT_OF_RANGE;
    }

    /* Normalize -0.0 to 0.0 */
    if (val == 0.0) {
        val = 0.0;
    }

    *out_gpa = val;
    return VALID_OK;
}

ValidationResult validation_validate_name(const char *input,
                                          char *out_name,
                                          size_t out_size,
                                          char *err_buf,
                                          size_t err_size) {
    return validate_text_field(input, "Name", out_name, out_size, err_buf, err_size);
}

ValidationResult validation_validate_course(const char *input,
                                            char *out_course,
                                            size_t out_size,
                                            char *err_buf,
                                            size_t err_size) {
    return validate_text_field(input, "Course", out_course, out_size, err_buf, err_size);
}

ValidationResult validation_validate_record(int id,
                                            const char *name,
                                            int age,
                                            const char *course,
                                            double gpa,
                                            char *err_buf,
                                            size_t err_size) {
    if (id < STUDENT_ID_MIN || id > STUDENT_ID_MAX) {
        set_error(err_buf, err_size,
                  "Student ID must be between %d and %d.",
                  STUDENT_ID_MIN, STUDENT_ID_MAX);
        return VALID_ERR_OUT_OF_RANGE;
    }

    char tmp[STUDENT_NAME_BUF_SIZE > STUDENT_COURSE_BUF_SIZE
                 ? STUDENT_NAME_BUF_SIZE
                 : STUDENT_COURSE_BUF_SIZE];
    ValidationResult res = validation_validate_name(name, tmp, sizeof(tmp), err_buf, err_size);
    if (res != VALID_OK) {
        return res;
    }

    if (age < STUDENT_AGE_MIN || age > STUDENT_AGE_MAX) {
        set_error(err_buf, err_size,
                  "Age must be between %d and %d.",
                  STUDENT_AGE_MIN, STUDENT_AGE_MAX);
        return VALID_ERR_OUT_OF_RANGE;
    }

    res = validation_validate_course(course, tmp, sizeof(tmp), err_buf, err_size);
    if (res != VALID_OK) {
        return res;
    }

    if (!isfinite(gpa) || gpa < STUDENT_GPA_MIN || gpa > STUDENT_GPA_MAX) {
        set_error(err_buf, err_size,
                  "GPA must be between %.1f and %.1f.",
                  STUDENT_GPA_MIN, STUDENT_GPA_MAX);
        return VALID_ERR_OUT_OF_RANGE;
    }

    return VALID_OK;
}

bool validation_contains_icase(const char *haystack, const char *needle) {
    if (!haystack || !needle) {
        return false;
    }
    if (*needle == '\0') {
        return true;
    }
    size_t needle_len = strlen(needle);
    for (const char *h = haystack; *h != '\0'; h++) {
        size_t i = 0;
        while (i < needle_len && h[i] != '\0' &&
               tolower((unsigned char)h[i]) == tolower((unsigned char)needle[i])) {
            i++;
        }
        if (i == needle_len) {
            return true;
        }
    }
    return false;
}

bool validation_equals_icase(const char *a, const char *b) {
    if (!a || !b) {
        return false;
    }
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return false;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}
