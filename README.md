# Instructor project

From this directory, configure and build with

```bash
cmake -S . -B build
cmake --build build
(cd InstructorManagementSystem && ../build/InstructorManagementSystem/instructor_tui)
```

Run tests with `ctest --test-dir build --output-on-failure`. CMake generates `build/compile_commands.json` for clangd and Helix. Open this directory or the `InstructorManagementSystem` directory in Helix after configuring.

See `InstructorManagementSystem/README.md` for usage and `InstructorManagementSystem/MODULE_GUIDE.md` for the course mapping.

Run the application from `InstructorManagementSystem` to use its existing records. Data files are relative to the working directory.
