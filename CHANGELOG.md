# Changelog

All notable changes to this project will be documented in this file.

## [2.0.0] - 2026-12-31

### Added
- Modular C11 architecture under `src/` (`main.c`, `ui.c/.h`, `student.c/.h`, `storage.c/.h`, `validation.c/.h`).
- Versioned V2 binary storage format (`SMGMTV02`) with explicit little-endian encoding, header validation, and IEEE 802.3 CRC32 integrity checksums.
- Atomic file writes using `mkstemp()`, `fchmod(0600)`, `fsync()`, and `rename()`, plus automatic `.bak` backups.
- Safe detection and migration of legacy V1 `students.dat` files with `.legacy.bak` backup.
- Redesigned native GTK3 desktop interface with HeaderBar, sidebar navigation, Dashboard KPI cards, Course Distribution bars, inline Add Student form, sortable/filterable TreeView with empty states, Data Tools page, and custom CSS styling.
- Live search across ID, name, and course, plus dynamic course filtering and column sorting.
- RFC 4180 CSV export and validated CSV import.
- Manual backup and validated restore workflow.
- Keyboard shortcuts (`Ctrl/Cmd+1..4`, `Ctrl/Cmd+N`, `Ctrl/Cmd+F`, `Delete`/`Backspace`).
- Delete confirmation dialog and inline non-blocking notification banner.
- `Makefile` supporting `all`, `run`, `install`, `uninstall`, and `clean`.
- Project documentation (`README.md`, `docs/ARCHITECTURE.md`, `docs/DEVELOPMENT.md`, `CONTRIBUTING.md`, `FINAL_AUDIT.md`, `LICENSE`, `.gitignore`).

### Removed
- Removed standalone `tests/` folder from the repository after verification to keep only application source, build files, and documentation.

### Fixed
- Replaced unsafe `atoi()` and `atof()` parsing with strict `strtol()` / `strtod()` validation.
- Enforced NUL termination across all string copies and loaded records.
- Added missing `<stdarg.h>` include for variadic formatting.
- Prevented buffer overflow and data corruption when loading tampered or truncated `students.dat` files.
- Prevented silent write failures by checking all I/O return values and rolling back in-memory mutations on disk error.
- Prevented invalid updates from overwriting existing student records.
- Formatted GPA consistently to two decimal places in the student table.
- Fixed missing confirmation before deleting a student record.
- Fixed README references to non-existent `install.md` and `student_mgmt.c`.

## [1.0.0] - Initial Prototype
- Single-file GTK3 prototype (`student_mgmt0.c`) with basic CRUD dialogs and raw binary storage (`students.dat`).
