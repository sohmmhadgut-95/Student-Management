#ifndef STUDENT_MGMT_STORAGE_H
#define STUDENT_MGMT_STORAGE_H

#include "student.h"

#include <stddef.h>

#define STORAGE_DEFAULT_FILE "students.dat"
#define STORAGE_MAGIC        "SMGMTV02"
#define STORAGE_VERSION      2U
#define STORAGE_HEADER_SIZE  24U
#define STORAGE_RECORD_SIZE  (4U + STUDENT_NAME_BUF_SIZE + 4U + STUDENT_COURSE_BUF_SIZE + 8U)

/* Legacy V1 format constants matching original student_mgmt0.c */
#define STORAGE_LEGACY_MAX_STUDENTS 100U
#define STORAGE_LEGACY_NAME_SIZE    50U
#define STORAGE_LEGACY_COURSE_SIZE  50U

/**
 * Loads student records from path into store.
 *
 * - Returns STUDENT_STATUS_MISSING if the file does not exist (store cleared).
 * - Returns STUDENT_OK for a valid V2 file (CRC32 and all records verified).
 * - Detects and safely migrates legacy V1 students.dat files, backing up the
 *   original to "<path>.legacy.bak" and returning STUDENT_STATUS_MIGRATED.
 * - Leaves store untouched and returns STUDENT_ERR_CORRUPT if invalid.
 */
StudentStatus storage_load(StudentStore *store,
                           const char *path,
                           char *err_buf,
                           size_t err_size);

/**
 * Atomically saves all records in store to path using the versioned V2 binary
 * format with IEEE CRC32 checksum. Creates a best-effort "<path>.bak" copy of
 * the previous file before replacing it, with owner-only permissions (0600).
 */
StudentStatus storage_save(const StudentStore *store,
                           const char *path,
                           char *err_buf,
                           size_t err_size);

/**
 * Copies src_path to backup_path safely after checking src_path is readable.
 */
StudentStatus storage_backup(const char *src_path,
                             const char *backup_path,
                             char *err_buf,
                             size_t err_size);

/**
 * Validates backup_path as a readable V2 (or legacy V1) data file before
 * copying it to dest_path and populating store.
 */
StudentStatus storage_restore(StudentStore *store,
                              const char *backup_path,
                              const char *dest_path,
                              char *err_buf,
                              size_t err_size);

/**
 * Exports all records in store to an RFC 4180 CSV file atomically.
 */
StudentStatus storage_export_csv(const StudentStore *store,
                                 const char *path,
                                 char *err_buf,
                                 size_t err_size);

/**
 * Imports student records from a CSV file into store.
 * Validates header and every row. Duplicate or invalid rows are skipped and
 * counted in out_skipped; valid new rows are counted in out_added.
 */
StudentStatus storage_import_csv(StudentStore *store,
                                 const char *path,
                                 size_t *out_added,
                                 size_t *out_skipped,
                                 char *err_buf,
                                 size_t err_size);

/**
 * Computes IEEE 802.3 CRC32 over data[0..len-1].
 */
unsigned int storage_crc32(const unsigned char *data, size_t len);

#endif /* STUDENT_MGMT_STORAGE_H */
