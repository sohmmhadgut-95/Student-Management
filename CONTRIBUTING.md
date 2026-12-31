# Contributing

Thank you for your interest in contributing to the Student Management System.

## Workflow

1. Fork the repository and create a descriptive feature or bugfix branch from `main`.
2. Keep changes focused and modular. Follow the separation between `validation`, `student`, `storage`, and `ui`.
3. Run validation before opening a pull request:
   ```bash
   make clean && make
   ```
4. Write clear commit messages describing the purpose of the change.

## Pull Request Checklist

- Code compiles cleanly with `-Wall -Wextra -Wpedantic -Wshadow -Wformat=2`.
- No compiled binaries, temporary files, or personal `students.dat` files are staged.
- Documentation is updated if behavior, storage format, or validation rules changed.
- Application builds and manual CRUD checks pass using a temporary `STUDENT_MGMT_DATA_FILE`.
