# Architecture Overview

## Design Principles

1. **Clear Separation of Concerns**: Core validation, domain logic, and persistence are written in pure C11/POSIX with zero dependency on GTK3.
2. **No Global Mutable State**: All application records live inside `StudentStore`, and GTK UI state lives in a heap-allocated `AppState` owned by the main window (`g_object_set_data_full`).
3. **Fail-Safe Mutations & Persistence**: Operations validate and write to temporary copies/files first so invalid inputs or I/O failures never corrupt existing records.
4. **Backward Compatibility**: Existing V1 `students.dat` files produced by the original single-file implementation are detected, backed up, and migrated safely.

## Module Responsibilities

### `src/validation.h` / `src/validation.c`
Pure ISO C11 module providing:
- `validation_safe_copy()`: Bounded copy with guaranteed NUL termination.
- `validation_trim_copy()`: Whitespace trimming, length check, control-character rejection.
- `validation_parse_id()`: Strict unsigned base-10 integer parsing (`1..INT_MAX`).
- `validation_parse_age()`: Strict integer parsing (`5..120`).
- `validation_parse_gpa()`: Strict decimal float parsing (`0.0..10.0`), rejecting `NaN`, `Inf`, hex floats, exponents, and trailing characters.
- `validation_validate_name()` / `validation_validate_course()`.
- `validation_validate_record()`: Full model-level invariant check reused by `student.c` and `storage.c`.
- Portable ASCII case-insensitive helpers (`validation_contains_icase`, `validation_equals_icase`).

### `src/student.h` / `src/student.c`
Pure ISO C11 domain model:
- `Student` struct (`id`, `name[100]`, `age`, `course[100]`, `double gpa`).
- `StudentStore` container (`items[MAX_STUDENTS]`, `count`).
- CRUD functions (`student_store_add`, `student_store_get`, `student_store_update`, `student_store_delete`).
- `student_store_search()`: Combined text query (ID, name, course) and course filter.
- `student_store_sort()`: Stable insertion sort with ID tie-breaking across all 5 fields.
- `student_store_compute_stats()`: Live aggregate GPA statistics and sorted per-course counts.
- `student_store_list_courses()`: Sorted distinct course names for the UI filter dropdown.

### `src/storage.h` / `src/storage.c`
C11 + POSIX persistence layer:
- **V2 Binary Format (`SMGMTV02`)**: Fixed 24-byte little-endian header (`magic[8]`, `version`, `record_size`, `count`, `crc32`) followed by `count` fixed 216-byte serialized records.
- **Integrity Verification**: Checks magic, version, record size, capacity bounds, exact byte size, IEEE 802.3 CRC32 checksum, NUL termination, uniqueness, and field validity.
- **Atomic Writes**: Creates a temp file via `mkstemp()` in the same directory with `0600` permissions, writes and `fsync()`s data, saves a best-effort `.bak` copy of the prior file, and replaces the target atomically with `rename()`.
- **Legacy V1 Migration**: Recognizes original `students.dat` (`int count` + `count * LegacyStudent`), backs up the original to `<path>.legacy.bak`, writes the migrated V2 file, and returns `STUDENT_STATUS_MIGRATED`.
- **CSV Export/Import**: RFC 4180 compliant quoting/unescaping with header validation and per-row error skipping.
- **Backup/Restore**: Copies and validates backups before overwriting the active database file.

### `src/ui.h` / `src/ui.c`
Native GTK3 desktop interface:
- Header bar with subtitle count and quick-add action.
- Sidebar navigation (`GtkListBox`) paired with `GtkStack` content pages:
  - **Dashboard**: Dynamic KPI cards, course distribution progress bars, quick actions.
  - **Students**: Search entry, course filter, sort dropdown + direction toggle, sortable `GtkTreeView` with custom GPA formatting (`%.2f`), empty state stack, View/Edit/Delete toolbar.
  - **Add Student**: Inline validated form with hints and immediate persistence.
  - **Data Tools**: Storage info card plus CSV Export/Import and Backup/Restore actions.
- Revealer-based inline notification banner (auto-hides for success/info, stays visible for errors).
- Destructive action confirmation dialogs (Delete Student, Restore Backup).
- Custom GTK CSS loaded via `GtkCssProvider`.

### `src/main.c`
Minimal entry point:
- Forces `setlocale(LC_NUMERIC, "C")` for consistent decimal parsing.
- Honors optional `STUDENT_MGMT_DATA_FILE` environment variable (defaults to `students.dat`).
- Initializes and runs `GtkApplication`.

## Data Flow: Saving a Change

```mermaid
sequenceDiagram
    participant User
    participant UI as ui.c
    participant Val as validation.c
    participant Store as student.c
    participant Disk as storage.c

    User->>UI: Submit Add / Edit form
    UI->>Val: Parse & validate all fields
    alt Validation fails
        Val-->>UI: Error message
        UI-->>User: Show inline error (record unchanged)
    else Validation succeeds
        UI->>Store: Apply change to StudentStore
        UI->>Disk: storage_save() atomically
        alt Disk save fails
            Disk-->>UI: STUDENT_ERR_IO
            UI->>Store: Roll back in-memory mutation
            UI-->>User: Display error banner
        else Disk save succeeds
            Disk-->>UI: STUDENT_OK
            UI-->>User: Refresh dashboard/table + success banner
        end
    end
```
