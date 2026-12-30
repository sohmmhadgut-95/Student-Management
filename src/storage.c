#define _POSIX_C_SOURCE 200809L

#include "storage.h"

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Exact legacy struct layout from original student_mgmt0.c */
typedef struct {
    int id;
    char name[STORAGE_LEGACY_NAME_SIZE];
    int age;
    char course[STORAGE_LEGACY_COURSE_SIZE];
    float gpa;
} LegacyStudent;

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

/* ---- Little-endian encoding helpers ---- */

static void write_u32_le(unsigned char *buf, uint32_t v) {
    buf[0] = (unsigned char)(v & 0xFFU);
    buf[1] = (unsigned char)((v >> 8) & 0xFFU);
    buf[2] = (unsigned char)((v >> 16) & 0xFFU);
    buf[3] = (unsigned char)((v >> 24) & 0xFFU);
}

static uint32_t read_u32_le(const unsigned char *buf) {
    return ((uint32_t)buf[0]) |
           ((uint32_t)buf[1] << 8) |
           ((uint32_t)buf[2] << 16) |
           ((uint32_t)buf[3] << 24);
}

static void write_u64_le(unsigned char *buf, uint64_t v) {
    for (int i = 0; i < 8; i++) {
        buf[i] = (unsigned char)((v >> (i * 8)) & 0xFFU);
    }
}

static uint64_t read_u64_le(const unsigned char *buf) {
    uint64_t v = 0;
    for (int i = 0; i < 8; i++) {
        v |= ((uint64_t)buf[i] << (i * 8));
    }
    return v;
}

static void write_double_le(unsigned char *buf, double d) {
    uint64_t bits = 0;
    memcpy(&bits, &d, sizeof(bits));
    write_u64_le(buf, bits);
}

static double read_double_le(const unsigned char *buf) {
    uint64_t bits = read_u64_le(buf);
    double d = 0.0;
    memcpy(&d, &bits, sizeof(d));
    return d;
}

/* ---- CRC32 (IEEE 802.3) ---- */

unsigned int storage_crc32(const unsigned char *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFU;
    if (!data && len > 0) {
        return 0;
    }
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint32_t)data[i];
        for (int b = 0; b < 8; b++) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1U);
            crc = (crc >> 1) ^ (0xEDB88320U & mask);
        }
    }
    return (unsigned int)(~crc);
}

/* ---- File / atomic write helpers ---- */

static FILE *open_temp_file(const char *target_path,
                            char *tmp_path_out,
                            size_t tmp_path_size,
                            char *err_buf,
                            size_t err_size) {
    if (strlen(target_path) + 20 >= tmp_path_size) {
        set_error(err_buf, err_size, "File path is too long.");
        return NULL;
    }

    const char *slash = strrchr(target_path, '/');
    if (slash) {
        size_t dir_len = (size_t)(slash - target_path + 1);
        snprintf(tmp_path_out, tmp_path_size, "%.*s.smgmt_tmp_XXXXXX",
                 (int)dir_len, target_path);
    } else {
        snprintf(tmp_path_out, tmp_path_size, ".smgmt_tmp_XXXXXX");
    }

    int fd = mkstemp(tmp_path_out);
    if (fd < 0) {
        set_error(err_buf, err_size,
                  "Could not create temporary file: %s", strerror(errno));
        return NULL;
    }

    /* Enforce owner-only read/write permissions. */
    (void)fchmod(fd, S_IRUSR | S_IWUSR);

    FILE *f = fdopen(fd, "wb");
    if (!f) {
        int saved = errno;
        close(fd);
        unlink(tmp_path_out);
        set_error(err_buf, err_size,
                  "Could not open temporary file stream: %s", strerror(saved));
        return NULL;
    }
    return f;
}

static bool finalize_temp_file(FILE *f,
                               const char *tmp_path,
                               const char *target_path,
                               char *err_buf,
                               size_t err_size) {
    if (fflush(f) != 0) {
        int saved = errno;
        fclose(f);
        unlink(tmp_path);
        set_error(err_buf, err_size, "Failed to flush data: %s", strerror(saved));
        return false;
    }

    int fd = fileno(f);
    if (fd >= 0 && fsync(fd) != 0) {
        /* fsync may fail on certain virtual filesystems; treat ENOTSUP/EINVAL as non-fatal. */
        if (errno != EINVAL && errno != ENOTSUP) {
            int saved = errno;
            fclose(f);
            unlink(tmp_path);
            set_error(err_buf, err_size, "Failed to sync data to disk: %s", strerror(saved));
            return false;
        }
    }

    if (fclose(f) != 0) {
        int saved = errno;
        unlink(tmp_path);
        set_error(err_buf, err_size, "Failed to close temporary file: %s", strerror(saved));
        return false;
    }

    if (rename(tmp_path, target_path) != 0) {
        int saved = errno;
        unlink(tmp_path);
        set_error(err_buf, err_size, "Failed to replace target file: %s", strerror(saved));
        return false;
    }

    return true;
}

static StudentStatus copy_file_atomic(const char *src_path,
                                      const char *dst_path,
                                      char *err_buf,
                                      size_t err_size) {
    FILE *src = fopen(src_path, "rb");
    if (!src) {
        set_error(err_buf, err_size,
                  "Could not open '%s': %s", src_path, strerror(errno));
        return STUDENT_ERR_IO;
    }

    char tmp_path[1024];
    FILE *dst = open_temp_file(dst_path, tmp_path, sizeof(tmp_path), err_buf, err_size);
    if (!dst) {
        fclose(src);
        return STUDENT_ERR_IO;
    }

    unsigned char buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), src)) > 0) {
        if (fwrite(buf, 1, n, dst) != n) {
            int saved = errno;
            fclose(src);
            fclose(dst);
            unlink(tmp_path);
            set_error(err_buf, err_size,
                      "Failed writing copy '%s': %s", dst_path, strerror(saved));
            return STUDENT_ERR_IO;
        }
    }

    if (ferror(src)) {
        fclose(src);
        fclose(dst);
        unlink(tmp_path);
        set_error(err_buf, err_size, "Failed reading '%s'.", src_path);
        return STUDENT_ERR_IO;
    }

    fclose(src);
    if (!finalize_temp_file(dst, tmp_path, dst_path, err_buf, err_size)) {
        return STUDENT_ERR_IO;
    }
    return STUDENT_OK;
}

static bool get_file_size(const char *path, size_t *out_size) {
    struct stat st;
    if (stat(path, &st) != 0 || st.st_size < 0) {
        return false;
    }
    if (!S_ISREG(st.st_mode)) {
        return false;
    }
    *out_size = (size_t)st.st_size;
    return true;
}

static bool ensure_null_terminated(const char *buf, size_t buf_size) {
    return memchr(buf, '\0', buf_size) != NULL;
}

static StudentStatus save_v2_file(const StudentStore *store,
                                  const char *path,
                                  bool create_backup,
                                  char *err_buf,
                                  size_t err_size) {
    if (!store || !path || path[0] == '\0') {
        set_error(err_buf, err_size, "Invalid save arguments.");
        return STUDENT_ERR_INVALID_ARG;
    }
    if (store->count > MAX_STUDENTS) {
        set_error(err_buf, err_size, "Student count exceeds maximum capacity.");
        return STUDENT_ERR_CAPACITY;
    }

    size_t payload_size = store->count * STORAGE_RECORD_SIZE;
    unsigned char *payload = NULL;
    if (payload_size > 0) {
        payload = (unsigned char *)calloc(store->count, STORAGE_RECORD_SIZE);
        if (!payload) {
            set_error(err_buf, err_size, "Out of memory while preparing save buffer.");
            return STUDENT_ERR_IO;
        }
        for (size_t i = 0; i < store->count; i++) {
            unsigned char *rec = payload + i * STORAGE_RECORD_SIZE;
            const Student *s = &store->items[i];
            size_t off = 0;

            write_u32_le(rec + off, (uint32_t)(int32_t)s->id);
            off += 4;

            size_t name_len = strnlen(s->name, STUDENT_NAME_BUF_SIZE - 1);
            memcpy(rec + off, s->name, name_len);
            off += STUDENT_NAME_BUF_SIZE;

            write_u32_le(rec + off, (uint32_t)(int32_t)s->age);
            off += 4;

            size_t course_len = strnlen(s->course, STUDENT_COURSE_BUF_SIZE - 1);
            memcpy(rec + off, s->course, course_len);
            off += STUDENT_COURSE_BUF_SIZE;

            write_double_le(rec + off, s->gpa);
        }
    }

    unsigned char header[STORAGE_HEADER_SIZE];
    memset(header, 0, sizeof(header));
    memcpy(header, STORAGE_MAGIC, 8);
    write_u32_le(header + 8, STORAGE_VERSION);
    write_u32_le(header + 12, STORAGE_RECORD_SIZE);
    write_u32_le(header + 16, (uint32_t)store->count);
    uint32_t crc = (uint32_t)storage_crc32(payload, payload_size);
    write_u32_le(header + 20, crc);

    /* Create backup of previous file before overwriting. */
    if (create_backup) {
        size_t existing_size = 0;
        if (get_file_size(path, &existing_size) && existing_size > 0) {
            char bak_path[1024];
            if (snprintf(bak_path, sizeof(bak_path), "%s.bak", path) < (int)sizeof(bak_path)) {
                (void)copy_file_atomic(path, bak_path, NULL, 0);
            }
        }
    }

    char tmp_path[1024];
    FILE *f = open_temp_file(path, tmp_path, sizeof(tmp_path), err_buf, err_size);
    if (!f) {
        free(payload);
        return STUDENT_ERR_IO;
    }

    if (fwrite(header, 1, sizeof(header), f) != sizeof(header) ||
        (payload_size > 0 && fwrite(payload, 1, payload_size, f) != payload_size)) {
        int saved = errno;
        free(payload);
        fclose(f);
        unlink(tmp_path);
        set_error(err_buf, err_size, "Failed writing data file: %s", strerror(saved));
        return STUDENT_ERR_IO;
    }

    free(payload);
    if (!finalize_temp_file(f, tmp_path, path, err_buf, err_size)) {
        return STUDENT_ERR_IO;
    }
    return STUDENT_OK;
}

static StudentStatus load_v2_buffer(const unsigned char *data,
                                    size_t file_size,
                                    StudentStore *out_store,
                                    char *err_buf,
                                    size_t err_size) {
    if (file_size < STORAGE_HEADER_SIZE) {
        set_error(err_buf, err_size, "Data file header is truncated.");
        return STUDENT_ERR_CORRUPT;
    }

    uint32_t version = read_u32_le(data + 8);
    uint32_t rec_size = read_u32_le(data + 12);
    uint32_t count = read_u32_le(data + 16);
    uint32_t stored_crc = read_u32_le(data + 20);

    if (version != STORAGE_VERSION) {
        set_error(err_buf, err_size, "Unsupported storage version (%u).", version);
        return STUDENT_ERR_CORRUPT;
    }
    if (rec_size != STORAGE_RECORD_SIZE) {
        set_error(err_buf, err_size, "Invalid record size in data file header.");
        return STUDENT_ERR_CORRUPT;
    }
    if (count > MAX_STUDENTS) {
        set_error(err_buf, err_size,
                  "Data file reports invalid record count (%u; max %d).",
                  count, MAX_STUDENTS);
        return STUDENT_ERR_CORRUPT;
    }

    size_t expected_payload = (size_t)count * STORAGE_RECORD_SIZE;
    if (file_size != STORAGE_HEADER_SIZE + expected_payload) {
        set_error(err_buf, err_size,
                  "Data file size mismatch (expected %zu bytes, found %zu bytes).",
                  STORAGE_HEADER_SIZE + expected_payload, file_size);
        return STUDENT_ERR_CORRUPT;
    }

    const unsigned char *payload = data + STORAGE_HEADER_SIZE;
    uint32_t actual_crc = (uint32_t)storage_crc32(payload, expected_payload);
    if (actual_crc != stored_crc) {
        set_error(err_buf, err_size,
                  "Data file checksum mismatch (expected 0x%08X, got 0x%08X).",
                  stored_crc, actual_crc);
        return STUDENT_ERR_CORRUPT;
    }

    student_store_init(out_store);
    for (uint32_t i = 0; i < count; i++) {
        const unsigned char *rec = payload + (size_t)i * STORAGE_RECORD_SIZE;
        size_t off = 0;

        Student s;
        memset(&s, 0, sizeof(s));

        s.id = (int)(int32_t)read_u32_le(rec + off);
        off += 4;

        const char *raw_name = (const char *)(rec + off);
        if (!ensure_null_terminated(raw_name, STUDENT_NAME_BUF_SIZE)) {
            set_error(err_buf, err_size,
                      "Record %u has an unterminated name field.", i + 1);
            return STUDENT_ERR_CORRUPT;
        }
        validation_safe_copy(s.name, sizeof(s.name), raw_name);
        off += STUDENT_NAME_BUF_SIZE;

        s.age = (int)(int32_t)read_u32_le(rec + off);
        off += 4;

        const char *raw_course = (const char *)(rec + off);
        if (!ensure_null_terminated(raw_course, STUDENT_COURSE_BUF_SIZE)) {
            set_error(err_buf, err_size,
                      "Record %u has an unterminated course field.", i + 1);
            return STUDENT_ERR_CORRUPT;
        }
        validation_safe_copy(s.course, sizeof(s.course), raw_course);
        off += STUDENT_COURSE_BUF_SIZE;

        s.gpa = read_double_le(rec + off);

        char add_err[256] = {0};
        StudentStatus st = student_store_add(out_store, &s, add_err, sizeof(add_err));
        if (st != STUDENT_OK) {
            set_error(err_buf, err_size, "Record %u is invalid: %s", i + 1, add_err);
            return STUDENT_ERR_CORRUPT;
        }
    }

    return STUDENT_OK;
}

static StudentStatus try_load_legacy_buffer(const unsigned char *data,
                                            size_t file_size,
                                            StudentStore *out_store,
                                            char *err_buf,
                                            size_t err_size) {
    if (file_size < sizeof(int)) {
        return STUDENT_ERR_CORRUPT;
    }

    int count = 0;
    memcpy(&count, data, sizeof(count));
    if (count < 0 || (unsigned int)count > STORAGE_LEGACY_MAX_STUDENTS) {
        return STUDENT_ERR_CORRUPT;
    }

    size_t expected = sizeof(int) + (size_t)count * sizeof(LegacyStudent);
    if (file_size != expected) {
        return STUDENT_ERR_CORRUPT;
    }

    student_store_init(out_store);
    const unsigned char *cursor = data + sizeof(int);
    for (int i = 0; i < count; i++) {
        LegacyStudent ls;
        memcpy(&ls, cursor, sizeof(ls));
        cursor += sizeof(ls);

        /* Ensure legacy strings terminate cleanly inside their 50-byte buffers. */
        char safe_name[STORAGE_LEGACY_NAME_SIZE + 1];
        memcpy(safe_name, ls.name, STORAGE_LEGACY_NAME_SIZE);
        safe_name[STORAGE_LEGACY_NAME_SIZE] = '\0';

        char safe_course[STORAGE_LEGACY_COURSE_SIZE + 1];
        memcpy(safe_course, ls.course, STORAGE_LEGACY_COURSE_SIZE);
        safe_course[STORAGE_LEGACY_COURSE_SIZE] = '\0';

        Student s;
        memset(&s, 0, sizeof(s));
        s.id = ls.id;
        validation_safe_copy(s.name, sizeof(s.name), safe_name);
        s.age = ls.age;
        validation_safe_copy(s.course, sizeof(s.course), safe_course);
        s.gpa = (double)ls.gpa;

        char add_err[256] = {0};
        if (student_store_add(out_store, &s, add_err, sizeof(add_err)) != STUDENT_OK) {
            set_error(err_buf, err_size,
                      "Legacy record %d failed validation: %s", i + 1, add_err);
            return STUDENT_ERR_CORRUPT;
        }
    }

    return STUDENT_OK;
}

static StudentStatus load_from_path_internal(StudentStore *store,
                                             const char *path,
                                             bool migrate_in_place,
                                             char *err_buf,
                                             size_t err_size) {
    if (!store || !path || path[0] == '\0') {
        set_error(err_buf, err_size, "Invalid load arguments.");
        return STUDENT_ERR_INVALID_ARG;
    }

    FILE *f = fopen(path, "rb");
    if (!f) {
        if (errno == ENOENT) {
            student_store_init(store);
            return STUDENT_STATUS_MISSING;
        }
        set_error(err_buf, err_size,
                  "Could not open '%s': %s", path, strerror(errno));
        return STUDENT_ERR_IO;
    }

    size_t file_size = 0;
    if (!get_file_size(path, &file_size)) {
        fclose(f);
        set_error(err_buf, err_size, "'%s' is not a regular readable file.", path);
        return STUDENT_ERR_IO;
    }

    if (file_size == 0) {
        fclose(f);
        set_error(err_buf, err_size, "Data file '%s' is empty.", path);
        return STUDENT_ERR_CORRUPT;
    }

    size_t max_reasonable = STORAGE_HEADER_SIZE + (size_t)MAX_STUDENTS * STORAGE_RECORD_SIZE;
    if (file_size > max_reasonable) {
        fclose(f);
        set_error(err_buf, err_size,
                  "Data file '%s' exceeds maximum valid size (%zu bytes).",
                  path, max_reasonable);
        return STUDENT_ERR_CORRUPT;
    }

    unsigned char *data = (unsigned char *)malloc(file_size);
    if (!data) {
        fclose(f);
        set_error(err_buf, err_size, "Out of memory while reading data file.");
        return STUDENT_ERR_IO;
    }

    size_t nread = fread(data, 1, file_size, f);
    int read_err = ferror(f);
    fclose(f);

    if (read_err || nread != file_size) {
        free(data);
        set_error(err_buf, err_size, "Failed reading '%s' completely.", path);
        return STUDENT_ERR_IO;
    }

    StudentStore temp_store;
    student_store_init(&temp_store);

    if (file_size >= 8 && memcmp(data, STORAGE_MAGIC, 8) == 0) {
        StudentStatus st = load_v2_buffer(data, file_size, &temp_store, err_buf, err_size);
        free(data);
        if (st == STUDENT_OK) {
            *store = temp_store;
        }
        return st;
    }

    /* Attempt safe detection and migration of legacy V1 format. */
    char legacy_err[256] = {0};
    if (try_load_legacy_buffer(data, file_size, &temp_store, legacy_err, sizeof(legacy_err)) == STUDENT_OK) {
        free(data);
        if (migrate_in_place) {
            char bak_path[1024];
            if (snprintf(bak_path, sizeof(bak_path), "%s.legacy.bak", path) < (int)sizeof(bak_path)) {
                StudentStatus bak_st = copy_file_atomic(path, bak_path, err_buf, err_size);
                if (bak_st != STUDENT_OK) {
                    /* Refuse to overwrite legacy file if backup failed. */
                    *store = temp_store;
                    return STUDENT_ERR_IO;
                }
            }
            StudentStatus save_st = save_v2_file(&temp_store, path, false, err_buf, err_size);
            if (save_st != STUDENT_OK) {
                return save_st;
            }
        }
        *store = temp_store;
        return STUDENT_STATUS_MIGRATED;
    }

    free(data);
    if (legacy_err[0] != '\0') {
        set_error(err_buf, err_size, "%s", legacy_err);
    } else {
        set_error(err_buf, err_size,
                  "Data file '%s' has an unrecognized or corrupted format.", path);
    }
    return STUDENT_ERR_CORRUPT;
}

StudentStatus storage_load(StudentStore *store,
                           const char *path,
                           char *err_buf,
                           size_t err_size) {
    return load_from_path_internal(store, path, true, err_buf, err_size);
}

StudentStatus storage_save(const StudentStore *store,
                           const char *path,
                           char *err_buf,
                           size_t err_size) {
    return save_v2_file(store, path, true, err_buf, err_size);
}

StudentStatus storage_backup(const char *src_path,
                             const char *backup_path,
                             char *err_buf,
                             size_t err_size) {
    if (!src_path || !backup_path || src_path[0] == '\0' || backup_path[0] == '\0') {
        set_error(err_buf, err_size, "Invalid backup file paths.");
        return STUDENT_ERR_INVALID_ARG;
    }
    return copy_file_atomic(src_path, backup_path, err_buf, err_size);
}

StudentStatus storage_restore(StudentStore *store,
                              const char *backup_path,
                              const char *dest_path,
                              char *err_buf,
                              size_t err_size) {
    if (!store || !backup_path || !dest_path) {
        set_error(err_buf, err_size, "Invalid restore arguments.");
        return STUDENT_ERR_INVALID_ARG;
    }

    StudentStore validated;
    student_store_init(&validated);
    StudentStatus st = load_from_path_internal(&validated, backup_path, false, err_buf, err_size);
    if (st != STUDENT_OK && st != STUDENT_STATUS_MIGRATED) {
        if (st == STUDENT_STATUS_MISSING) {
            set_error(err_buf, err_size, "Backup file '%s' does not exist.", backup_path);
            return STUDENT_ERR_IO;
        }
        return st;
    }

    StudentStatus save_st = save_v2_file(&validated, dest_path, true, err_buf, err_size);
    if (save_st != STUDENT_OK) {
        return save_st;
    }

    *store = validated;
    return STUDENT_OK;
}

/* ---- CSV export & import (RFC 4180) ---- */

static bool write_csv_field(FILE *f, const char *field) {
    bool needs_quote = false;
    for (const char *p = field; *p != '\0'; p++) {
        if (*p == ',' || *p == '"' || *p == '\n' || *p == '\r') {
            needs_quote = true;
            break;
        }
    }
    if (!needs_quote) {
        return fputs(field, f) != EOF;
    }
    if (fputc('"', f) == EOF) {
        return false;
    }
    for (const char *p = field; *p != '\0'; p++) {
        if (*p == '"') {
            if (fputs("\"\"", f) == EOF) {
                return false;
            }
        } else if (fputc(*p, f) == EOF) {
            return false;
        }
    }
    return fputc('"', f) != EOF;
}

StudentStatus storage_export_csv(const StudentStore *store,
                                 const char *path,
                                 char *err_buf,
                                 size_t err_size) {
    if (!store || !path || path[0] == '\0') {
        set_error(err_buf, err_size, "Invalid CSV export arguments.");
        return STUDENT_ERR_INVALID_ARG;
    }

    char tmp_path[1024];
    FILE *f = open_temp_file(path, tmp_path, sizeof(tmp_path), err_buf, err_size);
    if (!f) {
        return STUDENT_ERR_IO;
    }

    if (fputs("ID,Name,Age,Course,GPA\n", f) == EOF) {
        fclose(f);
        unlink(tmp_path);
        set_error(err_buf, err_size, "Failed writing CSV header.");
        return STUDENT_ERR_IO;
    }

    for (size_t i = 0; i < store->count; i++) {
        const Student *s = &store->items[i];
        if (fprintf(f, "%d,", s->id) < 0 ||
            !write_csv_field(f, s->name) ||
            fprintf(f, ",%d,", s->age) < 0 ||
            !write_csv_field(f, s->course) ||
            fprintf(f, ",%.2f\n", s->gpa) < 0) {
            fclose(f);
            unlink(tmp_path);
            set_error(err_buf, err_size, "Failed writing CSV row %zu.", i + 1);
            return STUDENT_ERR_IO;
        }
    }

    if (!finalize_temp_file(f, tmp_path, path, err_buf, err_size)) {
        return STUDENT_ERR_IO;
    }
    return STUDENT_OK;
}

static bool parse_csv_line(const char *line,
                           char fields[][256],
                           size_t max_fields,
                           size_t *out_count) {
    size_t field_idx = 0;
    const char *p = line;

    while (field_idx < max_fields) {
        size_t pos = 0;
        if (*p == '"') {
            p++;
            bool closed = false;
            while (*p != '\0') {
                if (*p == '"') {
                    if (*(p + 1) == '"') {
                        if (pos < 255) {
                            fields[field_idx][pos++] = '"';
                        }
                        p += 2;
                    } else {
                        p++;
                        closed = true;
                        break;
                    }
                } else {
                    if (pos < 255) {
                        fields[field_idx][pos++] = *p;
                    }
                    p++;
                }
            }
            if (!closed) {
                return false;
            }
            /* Skip optional whitespace after closing quote up to delimiter/EOL. */
            while (*p == ' ' || *p == '\t') {
                p++;
            }
        } else {
            while (*p != '\0' && *p != ',' && *p != '\r' && *p != '\n') {
                if (pos < 255) {
                    fields[field_idx][pos++] = *p;
                }
                p++;
            }
        }
        fields[field_idx][pos] = '\0';
        field_idx++;

        if (*p == ',') {
            p++;
            continue;
        }
        if (*p == '\r' || *p == '\n' || *p == '\0') {
            break;
        }
        return false;
    }

    *out_count = field_idx;
    return true;
}

StudentStatus storage_import_csv(StudentStore *store,
                                 const char *path,
                                 size_t *out_added,
                                 size_t *out_skipped,
                                 char *err_buf,
                                 size_t err_size) {
    if (!store || !path || path[0] == '\0') {
        set_error(err_buf, err_size, "Invalid CSV import arguments.");
        return STUDENT_ERR_INVALID_ARG;
    }

    FILE *f = fopen(path, "r");
    if (!f) {
        set_error(err_buf, err_size,
                  "Could not open CSV file '%s': %s", path, strerror(errno));
        return STUDENT_ERR_IO;
    }

    char line[1024];
    if (!fgets(line, sizeof(line), f)) {
        fclose(f);
        set_error(err_buf, err_size, "CSV file is empty.");
        return STUDENT_ERR_CORRUPT;
    }

    /* Validate header columns (case-insensitive). */
    char header[6][256];
    size_t hcount = 0;
    if (!parse_csv_line(line, header, 6, &hcount) || hcount != 5 ||
        !validation_equals_icase(header[0], "ID") ||
        !validation_equals_icase(header[1], "Name") ||
        !validation_equals_icase(header[2], "Age") ||
        !validation_equals_icase(header[3], "Course") ||
        !validation_equals_icase(header[4], "GPA")) {
        fclose(f);
        set_error(err_buf, err_size,
                  "Invalid CSV header. Expected: ID,Name,Age,Course,GPA");
        return STUDENT_ERR_CORRUPT;
    }

    StudentStore working = *store;
    size_t added = 0;
    size_t skipped = 0;

    while (fgets(line, sizeof(line), f)) {
        /* Skip blank lines */
        const char *p = line;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
            p++;
        }
        if (*p == '\0') {
            continue;
        }

        /* Ensure line wasn't truncated mid-record. */
        size_t len = strlen(line);
        if (len == sizeof(line) - 1 && line[len - 1] != '\n') {
            int ch;
            while ((ch = fgetc(f)) != '\n' && ch != EOF) {
            }
            skipped++;
            continue;
        }

        char fields[6][256];
        size_t fcount = 0;
        if (!parse_csv_line(line, fields, 6, &fcount) || fcount != 5) {
            skipped++;
            continue;
        }

        Student s;
        memset(&s, 0, sizeof(s));
        if (validation_parse_id(fields[0], &s.id, NULL, 0) != VALID_OK ||
            validation_validate_name(fields[1], s.name, sizeof(s.name), NULL, 0) != VALID_OK ||
            validation_parse_age(fields[2], &s.age, NULL, 0) != VALID_OK ||
            validation_validate_course(fields[3], s.course, sizeof(s.course), NULL, 0) != VALID_OK ||
            validation_parse_gpa(fields[4], &s.gpa, NULL, 0) != VALID_OK) {
            skipped++;
            continue;
        }

        if (student_store_add(&working, &s, NULL, 0) == STUDENT_OK) {
            added++;
        } else {
            skipped++;
        }
    }

    if (ferror(f)) {
        fclose(f);
        set_error(err_buf, err_size, "Error reading CSV file '%s'.", path);
        return STUDENT_ERR_IO;
    }

    fclose(f);
    *store = working;
    if (out_added) {
        *out_added = added;
    }
    if (out_skipped) {
        *out_skipped = skipped;
    }
    return STUDENT_OK;
}
