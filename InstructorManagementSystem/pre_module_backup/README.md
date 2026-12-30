# Instructor Management System

A C++17 terminal interface built with FTXUI.

## Build

Install a C++17 compiler, CMake 3.16 or newer, and Git. The first build downloads FTXUI v5.0.0 from GitHub.

```bash
cmake -S . -B build
cmake --build build
./build/instructor_tui
```

## Use

Use the arrow keys or Tab to move, Enter to select, and Escape to go back. Open a management section to add a record or select an existing record to edit or delete it. Reports shows the record counts by section.

Changes are saved to `instructor_records.txt` in the current working directory. Run the program from the same directory to load the same records. Dates and related course/instructor names are entered as text; the program does not enforce relationships between sections.

If FTXUI is already available locally, configure with `-DFETCHCONTENT_SOURCE_DIR_FTXUI=/path/to/FTXUI` to use that source directory.
