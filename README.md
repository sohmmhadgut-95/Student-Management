# Student Management System

A native desktop Student Management System built in **C (C11)** and **GTK3** for managing student records locally with full CRUD operations, strict input validation, versioned persistent storage with CRC32 integrity verification, CSV import/export, and backup/restore utilities.

## Overview

The application replaces fragile single-file prototype code with a clean, modular C architecture separating validation, domain logic, binary/CSV persistence, and the GTK3 graphical interface. All records are stored locally in `students.dat` without requiring a database server or network connection.

## Problem Statement

Lightweight desktop student record managers written in C frequently suffer from:
- Unsafe parsing (`atoi` / `atof`) that silently turns invalid text into `0`.
- Unbounded `strncpy` calls and missing NUL termination checks.
- Binary file reads that trust stored record counts without size or checksum validation.
- Silent write failures and immediate truncation risking permanent data loss.
- Monolithic source files mixing GTK widgets directly with business and I/O logic.

This project addresses each of those issues while preserving a simple, fast, native GTK3 desktop experience.

## Key Features

- **Add Student**: Integrated form with field-level validation, inline error feedback, whitespace trimming, and duplicate ID prevention.
- **View All Students**: Sortable, scrollable `GtkTreeView` table displaying ID, Name, Age, Course, and formatted GPA (`%.2f`), with a dedicated empty state panel when no records exist or match filters.
- **Search and Filter**: Live case-insensitive search by Student ID, Name, or Course, combined with a dynamic Course filter dropdown and ascending/descending sorting.
- **Update Student**: Single modal edit dialog prepopulated with existing values (ID read-only); validates before mutating and rolls back cleanly if saving fails.
- **Delete Student**: Confirmation dialog required before removal, with automatic backup creation (`.bak`) and disk-write rollback on error.
- **Dashboard Analytics**: Dynamic KPI cards (Total Students, Available Slots, Average GPA with min–max range, Distinct Courses) and visual Course Distribution bars computed directly from live records.
- **Versioned Storage and Integrity**: Custom V2 binary format (`SMGMTV02`) with explicit little-endian encoding, strict header/file-size validation, IEEE 802.3 CRC32 checksum, atomic temp-file writes with `fsync` + `rename`, owner-only file permissions (`0600`), and automatic migration from legacy V1 `students.dat` files.
- **CSV Import and Export**: RFC 4180 compliant export and validated import (reports added and skipped duplicate/invalid rows).
- **Backup and Restore**: Create verified database snapshots and validate backups before restoring.
- **Keyboard Shortcuts**:
  - `Ctrl/Cmd+1` — Dashboard
  - `Ctrl/Cmd+2` — Students directory
  - `Ctrl/Cmd+3` or `Ctrl/Cmd+N` — Add Student form
  - `Ctrl/Cmd+4` — Data Tools
  - `Ctrl/Cmd+F` — Focus search bar
  - `Double-click` row — Edit selected student
  - `Delete` / `Backspace` on row — Confirm delete selected student

## Application Screenshots

Screenshots have not been committed yet. After building and running `./student_mgmt`, capture and save the following images under `assets/screenshots/`:

- `assets/screenshots/dashboard.png` — Main Dashboard with live KPI cards and course distribution bars.
- `assets/screenshots/students-table.png` — Students directory with search, course filter, sort controls, and populated table.
- `assets/screenshots/add-student.png` — Integrated Add Student form showing inline validation.
- `assets/screenshots/edit-dialog.png` — Edit Student modal prepopulated with an existing record.
- `assets/screenshots/data-tools.png` — Data Tools page with CSV export/import and backup/restore cards.

## Technology Stack

- **Language**: C (ISO C11) with POSIX file utilities (`mkstemp`, `fchmod`, `fsync`, `rename`)
- **GUI Toolkit**: GTK3 (`gtk+-3.0`) with custom GTK CSS styling
- **Supporting Libraries**: GLib/GObject/Pango/Cairo (via GTK3), standard math library (`-lm`)
- **Build System**: GNU Make + `pkg-config`
- **Testing**: Lightweight standalone C unit tests + AddressSanitizer and UndefinedBehaviorSanitizer

## Application Architecture

```mermaid
flowchart LR
    Main["src/main.c\nGTK Application Bootstrap"] --> UI["src/ui.c / ui.h\nGTK3 Views, Forms, Dialogs, CSS"]
    UI --> Validation["src/validation.c / validation.h\nStrict Input & Text Validation"]
    UI --> Student["src/student.c / student.h\nCRUD, Search, Sort, Stats"]
    UI --> Storage["src/storage.c / storage.h\nV2 Binary I/O, Migration, CSV"]
    Student --> Validation
    Storage --> Student
    Storage --> Validation
    Storage <--> DataFile[("students.dat\n(V2 + CRC32 + .bak)")]
    Storage <--> CsvFile[("CSV Files\n(RFC 4180)")]
```

- `src/main.c` initializes `LC_NUMERIC` to `"C"` for consistent decimal parsing, reads the optional `STUDENT_MGMT_DATA_FILE` environment variable, and launches `GtkApplication`.
- `src/validation.c` provides pure C parsing (`strtol`, `strtod` with full error checking), whitespace trimming, control-character rejection, length enforcement, safe NUL-terminated copying, and portable case-insensitive matching.
- `src/student.c` manages the `StudentStore` collection (no global state), model-level validation, transactional updates, search/filtering, sorting, and live dashboard statistics.
- `src/storage.c` handles V2 binary serialization/deserialization, IEEE 802.3 CRC32 verification, atomic writes (`mkstemp` + `fsync` + `rename`), legacy V1 migration, backup/restore, and RFC 4180 CSV import/export.
- `src/ui.c` implements the native GTK3 interface (HeaderBar, sidebar navigation, stack pages, TreeView, inline notification banner, edit/view/delete dialogs, and native file choosers).

## Project Structure

```text
Student-Management/
├── README.md
├── LICENSE
├── .gitignore
├── Makefile
├── CHANGELOG.md
├── CONTRIBUTING.md
├── FINAL_AUDIT.md
├── src/
│   ├── main.c
│   ├── student.c
│   ├── student.h
│   ├── storage.c
│   ├── storage.h
│   ├── validation.c
│   ├── validation.h
│   ├── ui.c
│   └── ui.h
├── tests/
│   ├── test_student.c
│   ├── test_storage.c
│   └── test_validation.c
├── docs/
│   ├── ARCHITECTURE.md
│   └── DEVELOPMENT.md
└── assets/
    ├── icons/
    └── screenshots/
```

## Data Storage

By default, records are persisted to `students.dat` in the working directory. Set `STUDENT_MGMT_DATA_FILE` to override the location:

```bash
STUDENT_MGMT_DATA_FILE=/path/to/custom.dat ./student_mgmt
```

### V2 Binary Format (`SMGMTV02`)

| Offset | Size | Description |
|--------|------|-------------|
| `0` | 8 bytes | Magic identifier `"SMGMTV02"` |
| `8` | 4 bytes | Format version (`uint32_t`, little-endian, `2`) |
| `12` | 4 bytes | Record size (`uint32_t`, little-endian, `216`) |
| `16` | 4 bytes | Record count (`uint32_t`, little-endian, `0..1000`) |
| `20` | 4 bytes | IEEE 802.3 CRC32 checksum of the payload |
| `24` | `count × 216` | Serialized records (`id`, `name[100]`, `age`, `course[100]`, `gpa`) |

### Safety & Legacy Migration

- Writes go to a temporary file in the same directory (`0600` permissions), are flushed and synced (`fsync`), and replace the target atomically via `rename()`.
- Before overwriting an existing file, a backup is written to `<data_file>.bak`.
- Existing V1 `students.dat` files produced by the original `student_mgmt0.c` prototype (up to 100 records with 50-byte name/course buffers and `float` GPA) are detected by exact file size and record validation, backed up to `<data_file>.legacy.bak`, and migrated to V2 automatically.
- Corrupted, truncated, empty, or checksum-mismatched files are rejected without modifying the file on disk.

## Installation Requirements

- C compiler supporting C11 (`clang` or `gcc`)
- `make`
- `pkg-config`
- GTK3 development headers and libraries (`gtk+-3.0`, including GLib/GObject/Pango/Cairo)

## Installation on macOS

Using Homebrew (Apple Silicon or Intel):

```bash
brew install gtk+3 pkg-config
```

Verify detection:

```bash
pkg-config --modversion gtk+-3.0
```

## Installation on Linux

- **Ubuntu / Debian**:
  ```bash
  sudo apt update && sudo apt install build-essential pkg-config libgtk-3-dev
  ```
- **Fedora**:
  ```bash
  sudo dnf install gcc make pkgconf-pkg-config gtk3-devel
  ```
- **Arch Linux**:
  ```bash
  sudo pacman -S base-devel pkgconf gtk3
  ```

## Build Instructions

```bash
make
```

Available Makefile targets:

| Target | Purpose |
|--------|---------|
| `make` | Check GTK3 dependencies and build `./student_mgmt` |
| `make run` | Build if needed and launch the application |
| `make test` | Build and run standalone C unit tests (no GTK required) |
| `make sanitize` | Run unit tests with AddressSanitizer and UndefinedBehaviorSanitizer |
| `make install` | Install binary to `$(PREFIX)/bin` (default `/usr/local/bin`) |
| `make uninstall` | Remove installed binary |
| `make clean` | Remove `build/` artifacts and `./student_mgmt` |

## Running the Application

```bash
./student_mgmt
```

Or via Make:

```bash
make run
```

## Application Usage

1. **Dashboard**: Inspect live totals, remaining capacity, average GPA, min/max range, and course distribution.
2. **Add Student**: Open **Add Student** from the sidebar or header button, enter validated values, and click **Add Student** (or press `Enter`).
3. **Students**: Use the search box to filter by ID, name, or course, pick a course from the dropdown, and sort via the combo box or clickable table headers.
4. **View / Edit / Delete**: Select a row to inspect details, double-click (or click **Edit**) to modify fields in place, or click **Delete** (or press `Delete`/`Backspace`) to remove with confirmation.
5. **Data Tools**: Export records to CSV, import validated CSV files, save a binary backup, or restore a validated backup.

## Student Record Management

- **Maximum capacity**: `1000` records (`MAX_STUDENTS`).
- **Student ID**: Unique positive integer (`1` to `2147483647`), immutable after creation.
- **Name**: Required trimmed text (`1` to `99` characters, no ASCII control characters).
- **Age**: Whole number (`5` to `120`).
- **Course**: Required trimmed text (`1` to `99` characters, no ASCII control characters).
- **GPA**: Decimal number (`0.0` to `10.0`, dot decimal separator, rejects `NaN`, `Inf`, exponents, and trailing garbage).

## Validation and Data Integrity

- Replaces `atoi()` and `atof()` with strict `strtol()` and `strtod()` wrappers checking `errno`, exact character consumption, range bounds, and `isfinite()`.
- Every string copy uses explicit bounded length and guaranteed NUL termination (`validation_safe_copy`).
- Updates validate into a temporary `Student` struct first; if validation or disk saving fails, the original record is preserved intact.
- Loads populate a temporary `StudentStore` and verify magic bytes, version, record size, record count (`<= MAX_STUDENTS`), exact file size, IEEE CRC32 checksum, NUL termination, uniqueness, and field constraints before accepting data.

## Testing

Run the automated core test suite (independent of GTK3):

```bash
make test
```

Run with AddressSanitizer and UndefinedBehaviorSanitizer:

```bash
make sanitize
```

Tests cover:
- ID, age, GPA, name, and course validation (boundaries, whitespace, overflow, NaN/Inf, control characters, length limits).
- Adding, duplicate rejection, capacity limits, lookup (existing/missing), transactional updates, deletion, search/filtering, sorting, and statistics.
- Binary V2 roundtrip, `.bak` creation, missing file handling, empty/garbage/CRC-corrupted file rejection, legacy V1 migration with `.legacy.bak` backup, backup/restore, and RFC 4180 CSV export/import with invalid/duplicate row skipping.

See `FINAL_AUDIT.md` for exact verification results in the build environment.

## Known Limitations

- Designed for single-user local desktop usage (no multi-user locking or network sync).
- Fixed capacity of `1000` student records in memory (configurable via `MAX_STUDENTS` at compile time).
- GPA scale is fixed to `0.0–10.0` and uses `.` as decimal separator (`LC_NUMERIC=C`).
- Case-insensitive search and sorting operate on ASCII bytes (`tolower`); Unicode collation is not implemented.
- CSV fields containing embedded newlines or exceeding 255 bytes per cell are not supported.
- Legacy V1 migration assumes native host struct alignment/endianness matching the original `student_mgmt0.c` binary.
- Tested on macOS (Apple Silicon, arm64). Linux build instructions are provided for standard distributions but were not executed on Linux during this reconstruction.

## Future Enhancements

- Optional configurable GPA scale (e.g., `4.0` vs `10.0`).
- SQLite backend option for larger datasets and concurrent access.
- Automated headless GUI smoke tests (e.g., Xvfb on Linux CI).
- GitHub Actions CI workflow for automated Linux/macOS build and sanitizer runs.
- Printable PDF/HTML student transcripts and summary reports.
- Custom application icon and desktop entry (`.desktop` / macOS `.app` bundle).

## Contributing

Contributions are welcome. Please read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request.

## License

This project is licensed under the [MIT License](LICENSE).

## Author

**Soham Mhadgut**

- GitHub: https://github.com/sohmmhadgut-95
- LinkedIn: https://www.linkedin.com/in/soham-mhadgut-41199b383/
