# Instructor Management System

A C++17 school project with an FTXUI terminal interface. The application code uses arrays, structures, pointers, functions, control statements, recursion, and file streams. See [the module guide](MODULE_GUIDE.md) for examples and chapter references.

## Build from the parent `project` directory

```bash
cmake -S . -B build
cmake --build build
(cd InstructorManagementSystem && ../build/InstructorManagementSystem/instructor_tui)
```

The parent build also produces `course_lab` and `ims_tests` under `build/InstructorManagementSystem`. Run `ctest --test-dir build --output-on-failure` from the parent directory. CMake exports `build/compile_commands.json` for clangd and Helix.

## Build and run from this directory

Install CMake 3.16+, Git, and a C++17 compiler. The first configure downloads FTXUI v5.0.0 from GitHub.

```bash
cmake -S . -B build
cmake --build build
./build/instructor_tui
```

To use an existing FTXUI source checkout, add `-DFETCHCONTENT_SOURCE_DIR_FTXUI=/path/to/FTXUI` to the configure command.

Use arrow keys or Tab to navigate, Enter to select, and Escape to go back. Add records through each section, or select a record to edit or delete it. Find by ID opens a record directly.

Register instructors and courses before classes. Absences and disciplinary records require a registered instructor. Makeup classes require a registered class and instructor. Names and codes are case-sensitive and must be unique within their respective sections. Referenced keys cannot be renamed or deleted until their references are removed. Each section supports 100 active records and each field accepts up to 79 bytes.

Reports show section totals, the makeup-to-absence ratio, and class and absence counts for the first eight instructors alphabetically. Activity log shows the latest eight changes.

## Files and command-line arguments

The default database is `instructor_database.dat` and the sequential activity log is `instructor_database.log` in the current working directory. Run from the same directory to see the same data. To choose a different pair of files, supply a prefix.

```bash
./build/instructor_tui my_class
./build/instructor_tui --help
```

On first use of the default database, an existing `instructor_records.txt` from the earlier interface is imported. The original text file is retained. Existing imported records are preserved without revalidating relationships. Back up the database before making major changes.

The random-access file uses fixed-size native C++ records. It is intended for the same compiler/platform family and is not a portable interchange format. The activity log is written after the database update; if log writing fails, the interface reports that the data was saved and the log failed. The program is intended for one running instance at a time.

## Tests

```bash
ctest --test-dir build --output-on-failure
```

The optional `./build/course_lab` console program provides hands-on exercises for the remaining introductory topics, including `cin`, numeric conversions, conditional and bitwise operators, `goto`, and recursive factorial. The main management application remains an FTXUI program.

The tests exercise record validation, persistence, references, deletion, recursion, logging, and corrupt-file rejection.
