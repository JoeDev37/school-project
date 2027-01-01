# Course module guide

This guide connects the project to the chapters of *Computer programming Module.pdf*. Page numbers refer to the printed pages in the module.

## Chapter 1 — Introduction and problem solving (pp. 4–15)

The problem is maintaining instructor, course, class, absence, makeup, and disciplinary records. Inputs are form fields and menu choices. Outputs are records, reports, and files. The program follows this algorithm when adding a record.

```text
START
  Select a section
  Find a free slot
  Read the three fields
  If a field is empty or too long, show an error and return to the form
  If the key is duplicated or a reference is missing, show an error
  Otherwise assign an ID and write the record to its slot
  Append an activity entry
  Display the updated record list
END
```

The decision flow can be drawn as a flowchart with a start, input, validation decision, error path back to input, file write, and end. The same problem-solving process is used for editing and deletion.

C++ is a high-level language. The compiler preprocesses the `#include` directives, compiles the source files into object code, and links them with FTXUI and the C++ libraries. CMake generates the build commands. The operating system loads the executable when it runs. Translators and language generations are background concepts discussed in the module.

## Chapter 2 — Basics (pp. 16–44)

- `main.cpp` contains `main`, comments, declarations, input handling, and output. FTXUI receives interactive input. The help and startup error messages use `cout` and `cerr`. File streams use the same extraction and insertion operators taught for `cin` and `cout`.
- `int`, `char`, `bool`, strings, constants, and variables appear throughout. Constants in `system.h` define section, field, and capacity limits.
- Assignment, arithmetic, relational and logical operators occur in validation, counters, ID parsing, and file offsets. Increment and decrement update counters and loop positions.
- The companion `course_lab.cpp` uses `cin` and `cout` for teaching exercises, a conditional operator for load status, and bitwise shifts and compound assignment for a weekday schedule. Its workload exercise converts integer minutes to floating-point hours.
- `sizeof` determines record and header sizes. Explicit conversions in file offsets and ID parsing keep types clear. Parentheses in offset and overflow calculations make precedence explicit.
- Syntax errors are detected during compilation. File-open failures and invalid input are reported at runtime. Tests check logical behavior and corrupt files.

## Chapter 3 — Control statements (pp. 45–91)

- `if`, `else`, nested decisions, and logical combinations validate fields, references, and deletion.
- The `switch` in `main.cpp` renders pages and handles Escape navigation.
- `for` loops traverse sections, fields, and records. `while` loops parse text and sort report entries. A `do-while` loop searches the fixed record slots.
- `continue` skips unused and deleted records. `break` ends switch cases. The companion `course_lab.cpp` demonstrates `goto` for retrying invalid console input. The management application uses structured returns and loops.

## Chapter 4 — Functions and arguments (pp. 92–114)

- Function declarations live in `system.h` and definitions in `system.cpp`. Functions separate searching, validation, saving, and reporting.
- Integers are passed by value. References pass the management system and output messages without copying the full structure. Const references protect read-only inputs.
- `greatestCommonDivisor` uses recursion to reduce the makeup-to-absence ratio. `countAllRecords` recursively totals section counts. Both have base cases. The companion lab also computes factorial recursively with a bounded input.

## Chapter 5 — Arrays, pointers and strings (pp. 115–136)

- Section records, field labels, and visible slots use one-dimensional arrays. Each record contains a two-dimensional character array for its three fields.
- `copyField` checks capacity and copies characters through pointers. `parseId` walks a character pointer. `strcmp`, `strlen`, and `memchr` compare or inspect C strings.
- String input is bounded before copying into fixed-size buffers. String concatenation builds menu labels and messages.
- The report allocates a dynamic array of slot numbers with `new[]`, checks allocation, and releases it with `delete[]`. It sorts those indices alphabetically.
- FTXUI requires standard strings and vectors for its menu API. Named callback functions use shared interface state in main.cpp.

## Chapter 6 — Structures (pp. 137–142)

`Record` groups an ID and three fields. `Section` groups a title, labels, an array of records, and the next ID. `ManagementSystem` groups the sections and file names. Member access and references appear throughout the program.

## Chapter 7 — File management (pp. 143–158)

- Input and output streams open, read, write, and close files. Stream states detect failures. A C file-open check with errno distinguishes missing files from files that cannot be read.
- The activity log is a sequential text file opened in append mode and read line by line.
- The database is a fixed-record random-access binary file. A header identifies its format. The binary reads and writes use the character-pointer cast syntax shown in the module. `seekp` locates a slot and `write` updates that record. Find by ID uses `seekg` and `read` to retrieve the selected slot. Startup reads the header and records using `read`. Negative IDs mark deleted slots.
- The earlier text format is read on first use of the default database.
- `main(int argc, char* argv[])` accepts a database prefix or `--help`.

The optional `course_lab` executable lets you practice arithmetic, nested decisions, loops, dynamic arrays, C strings, and recursion with console input. Build it with the same CMake command as the TUI.

The module also contains exercises and historical examples unrelated to instructor management. The application uses the relevant concepts in its actual workflows. FTXUI and CMake are additional tools retained for the requested terminal interface.
