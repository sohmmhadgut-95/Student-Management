# Development Guide

## Prerequisites

- **macOS**: Xcode Command Line Tools + `brew install gtk+3 pkg-config`
- **Ubuntu / Debian**: `sudo apt install build-essential pkg-config libgtk-3-dev`
- **Fedora**: `sudo dnf install gcc make pkgconf-pkg-config gtk3-devel`

## Common Commands

```bash
# Build the GTK3 desktop executable
make

# Launch the application with a temporary data file for development
STUDENT_MGMT_DATA_FILE=/tmp/dev_students.dat make run

# Run pure C unit tests (fast, no GTK required)
make test

# Run unit tests with AddressSanitizer and UndefinedBehaviorSanitizer
make sanitize

# Clean all build artifacts
make clean
```

## Coding Conventions

- Target **ISO C11** (`-std=c11`) with strict warnings (`-Wall -Wextra -Wpedantic -Wshadow -Wformat=2`).
- Keep GTK headers out of `validation.*`, `student.*`, and `storage.*` so core logic stays independently testable.
- Never use `atoi()`, `atof()`, or unbounded `strcpy()` / unchecked `strncpy()`.
- Validate inputs into temporary structs/variables before mutating `StudentStore` or overwriting files.
- Always check return values from `fopen`, `fread`, `fwrite`, `fflush`, `fclose`, and `rename`.
- Free every GLib-allocated string (`g_free`) and unreference owned GObjects cleanly.

## Testing Guidelines

When modifying core logic or storage code:
1. Add or update assertions in `tests/test_validation.c`, `tests/test_student.c`, or `tests/test_storage.c`.
2. Ensure both `make test` and `make sanitize` pass with zero warnings and zero sanitizer errors.
3. Ensure `make clean && make` builds the GTK3 binary cleanly.
4. Manually exercise Add, Search, Filter, Sort, Edit, Delete, CSV Export/Import, and Backup/Restore using a disposable `STUDENT_MGMT_DATA_FILE` path so local records are untouched.
