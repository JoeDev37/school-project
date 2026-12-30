#include "system.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>

namespace {
struct FileHeader {
  char signature[8];
  int version;
  int recordSize;
  int sections;
  int slots;
};

FileHeader makeHeader() {
  FileHeader header = {{'I', 'M', 'S', 'D', 'B', '0', '1', '\0'}, 1,
                       static_cast<int>(sizeof(Record)), SECTION_COUNT, MAX_RECORDS};
  return header;
}

std::streamoff recordOffset(int section, int slot) {
  return static_cast<std::streamoff>(sizeof(FileHeader)) +
         (static_cast<std::streamoff>(section) * MAX_RECORDS + slot) * sizeof(Record);
}

// Read the quoted text used by the previous version, including escaped quotes.
bool readQuoted(std::istream& input, char destination[], int capacity) {
  char ch;
  input >> std::ws;
  if (!input.get(ch) || ch != '"') return false;
  int length = 0;
  while (input.get(ch)) {
    if (ch == '"') {
      destination[length] = '\0';
      return true;
    }
    if (ch == '\\' && !input.get(ch)) return false;
    if (length >= capacity - 1) return false;
    destination[length++] = ch;
  }
  return false;
}

bool importLegacy(ManagementSystem& system, std::string& message) {
  std::ifstream input("instructor_records.txt");
  if (!input) {
    // A file that exists but cannot be opened must not be silently ignored.
    std::error_code error;
    bool exists = std::filesystem::exists("instructor_records.txt", error);
    if (exists || error) {
      message = "Cannot read the old records file.";
      return false;
    }
    return true;
  }
  int section;
  input >> std::ws;
  while (input.peek() != std::char_traits<char>::eof()) {
    Record record = {};
    if (!(input >> section) || section < 0 || section >= SECTION_COUNT) {
      message = "Invalid section in old records file.";
      return false;
    }
    for (int field = 0; field < FIELD_COUNT; ++field) {
      if (!readQuoted(input, record.fields[field], FIELD_SIZE)) {
        message = "Invalid or oversized field in old records file.";
        return false;
      }
    }
    Section& target = system.sections[section];
    int slot = findFreeSlot(target);
    if (slot < 0) {
      message = "Old records exceed the section capacity.";
      return false;
    }
    record.id = target.nextId++;
    target.records[slot] = record;
    input >> std::ws;
  }
  if (input.bad()) {
    message = "Error reading old records file.";
    return false;
  }
  return true;
}

bool createDatabase(const ManagementSystem& system, std::string& message) {
  const std::string temporary = system.databaseFile + ".tmp";
  std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
  if (!output) {
    message = "Cannot create database.";
    return false;
  }
  FileHeader header = makeHeader();
  output.write(reinterpret_cast<const char*>(&header), sizeof(header));
  for (int section = 0; section < SECTION_COUNT; ++section)
    for (int slot = 0; slot < MAX_RECORDS; ++slot)
      output.write(reinterpret_cast<const char*>(&system.sections[section].records[slot]),
                   sizeof(Record));
  output.close();
  if (!output || std::rename(temporary.c_str(), system.databaseFile.c_str()) != 0) {
    message = "Cannot finish creating database.";
    return false;
  }
  return true;
}

bool appendLog(const ManagementSystem& system, const char* action, int section, int id) {
  std::ofstream log(system.logFile, std::ios::app);
  if (!log) return false;
  log << action << " | " << system.sections[section].title << " | ID " << id << '\n';
  log.close();
  return static_cast<bool>(log);
}
}  // namespace

void initializeSystem(ManagementSystem& system, const char* prefix) {
  const char* titles[SECTION_COUNT] = {
      "Instructor Management", "Course Management", "Class Management",
      "Absence Management", "Makeup Class Management", "Disciplinary Records"};
  const char* labels[SECTION_COUNT][FIELD_COUNT] = {
      {"Name", "Department", "Email"},
      {"Course code", "Course name", "Department"},
      {"Class name", "Course code", "Instructor"},
      {"Instructor", "Date", "Reason"},
      {"Class name", "Date", "Instructor"},
      {"Instructor", "Date", "Details"}};
  for (int section = 0; section < SECTION_COUNT; ++section) {
    Section& current = system.sections[section];
    current.title = titles[section];
    current.nextId = 1;
    for (int field = 0; field < FIELD_COUNT; ++field)
      current.labels[field] = labels[section][field];
    for (int slot = 0; slot < MAX_RECORDS; ++slot) current.records[slot] = Record{};
  }
  system.databaseFile = std::string(prefix) + ".dat";
  system.logFile = std::string(prefix) + ".log";
}

bool copyField(char* destination, const char* source, int capacity) {
  if (destination == nullptr || source == nullptr || capacity <= 0) return false;
  if (std::strlen(source) >= static_cast<std::size_t>(capacity)) return false;
  while (*source != '\0') *destination++ = *source++;
  *destination = '\0';
  return true;
}

int findFreeSlot(const Section& section) {
  for (int slot = 0; slot < MAX_RECORDS; ++slot)
    if (section.records[slot].id <= 0) return slot;
  return -1;
}

int countRecords(const Section& section) {
  int count = 0;
  for (int slot = 0; slot < MAX_RECORDS; ++slot)
    if (section.records[slot].id > 0) ++count;
  return count;
}

int findRecordById(const Section& section, int id) {
  int slot = 0;
  do {
    const Record* record = &section.records[slot];
    if (record->id == id && id > 0) return slot;
    ++slot;
  } while (slot < MAX_RECORDS);
  return -1;
}

namespace {
int findField(const Section& section, int field, const char* value, int skipSlot) {
  for (int slot = 0; slot < MAX_RECORDS; ++slot) {
    const Record& record = section.records[slot];
    if (slot == skipSlot || record.id <= 0) continue;
    if (std::strcmp(record.fields[field], value) == 0) return slot;
  }
  return -1;
}
}  // namespace

// Names and course codes are used as references in other sections.
bool canRemoveKey(const ManagementSystem& system, int section, int slot,
                  std::string& message) {
  if (section < 0 || section >= SECTION_COUNT || slot < 0 || slot >= MAX_RECORDS) {
    message = "Invalid record position.";
    return false;
  }
  const char* key = system.sections[section].records[slot].fields[0];
  bool used = false;
  if (section == 0) {
    used = findField(system.sections[2], 2, key, -1) >= 0 ||
           findField(system.sections[3], 0, key, -1) >= 0 ||
           findField(system.sections[4], 2, key, -1) >= 0 ||
           findField(system.sections[5], 0, key, -1) >= 0;
  } else if (section == 1) {
    used = findField(system.sections[2], 1, key, -1) >= 0;
  } else if (section == 2) {
    used = findField(system.sections[4], 0, key, -1) >= 0;
  }
  if (used) message = "This record is referenced by another section.";
  return !used;
}

bool validateRecord(const ManagementSystem& system, int section, int slot,
                    const Record& record, std::string& message) {
  if (section < 0 || section >= SECTION_COUNT || slot < 0 || slot >= MAX_RECORDS) {
    message = "Invalid record position.";
    return false;
  }
  const Section& current = system.sections[section];
  if (section <= 2 && findField(current, 0, record.fields[0], slot) >= 0) {
    message = "This name or course code already exists.";
    return false;
  }
  if (current.records[slot].id > 0 &&
      std::strcmp(current.records[slot].fields[0], record.fields[0]) != 0 &&
      !canRemoveKey(system, section, slot, message)) return false;

  if (section == 2) {
    if (findField(system.sections[1], 0, record.fields[1], -1) < 0 ||
        findField(system.sections[0], 0, record.fields[2], -1) < 0) {
      message = "Register the course code and instructor first.";
      return false;
    }
  } else if (section == 3 || section == 5) {
    if (findField(system.sections[0], 0, record.fields[0], -1) < 0) {
      message = "Register the instructor first.";
      return false;
    }
  } else if (section == 4) {
    if (findField(system.sections[2], 0, record.fields[0], -1) < 0 ||
        findField(system.sections[0], 0, record.fields[2], -1) < 0) {
      message = "Register the class and instructor first.";
      return false;
    }
  }
  return true;
}

int greatestCommonDivisor(int a, int b) {
  if (b == 0) return a;
  return greatestCommonDivisor(b, a % b);
}

int countAllRecords(const ManagementSystem& system, int section) {
  if (section >= SECTION_COUNT) return 0;
  return countRecords(system.sections[section]) + countAllRecords(system, section + 1);
}

bool loadDatabase(ManagementSystem& system, std::string& message) {
  std::ifstream input(system.databaseFile, std::ios::binary);
  if (!input) {
    // Check for an existing unreadable file before creating anything.
    std::error_code error;
    bool exists = std::filesystem::exists(system.databaseFile, error);
    if (exists || error) {
      message = "Cannot open database for reading.";
      return false;
    }
    if (system.databaseFile == "instructor_database.dat" && !importLegacy(system, message))
      return false;
    return createDatabase(system, message);
  }
  FileHeader header = {};
  FileHeader expected = makeHeader();
  input.read(reinterpret_cast<char*>(&header), sizeof(header));
  if (!input || std::memcmp(header.signature, expected.signature, sizeof(header.signature)) != 0 ||
      header.version != expected.version || header.recordSize != expected.recordSize ||
      header.sections != SECTION_COUNT || header.slots != MAX_RECORDS) {
    message = "Database format is invalid. The file was left unchanged.";
    return false;
  }
  for (int section = 0; section < SECTION_COUNT; ++section) {
    Section& current = system.sections[section];
    for (int slot = 0; slot < MAX_RECORDS; ++slot) {
      Record& record = current.records[slot];
      input.read(reinterpret_cast<char*>(&record), sizeof(record));
      if (!input || record.id == (-2147483647 - 1)) {
        message = "Database is incomplete or invalid.";
        return false;
      }
      for (int field = 0; field < FIELD_COUNT; ++field) {
        if (std::memchr(record.fields[field], '\0', FIELD_SIZE) == nullptr) {
          message = "Database contains an invalid field.";
          return false;
        }
      }
      int id = record.id < 0 ? -record.id : record.id;
      if (id >= current.nextId) {
        if (id == 2147483647) {
          message = "Database ID limit reached.";
          return false;
        }
        current.nextId = id + 1;
      }
    }
  }
  return true;
}

bool readStoredRecord(const ManagementSystem& system, int section, int slot,
                      Record& record, std::string& message) {
  if (section < 0 || section >= SECTION_COUNT || slot < 0 || slot >= MAX_RECORDS) {
    message = "Invalid record position.";
    return false;
  }
  std::ifstream file(system.databaseFile, std::ios::binary);
  file.seekg(recordOffset(section, slot), std::ios::beg);
  file.read(reinterpret_cast<char*>(&record), sizeof(record));
  if (!file) {
    message = "Cannot read the requested database slot.";
    return false;
  }
  return true;
}

bool saveRecord(ManagementSystem& system, int section, int slot,
                const Record& record, std::string& message) {
  if (section < 0 || section >= SECTION_COUNT || slot < 0 || slot >= MAX_RECORDS) {
    message = "Invalid record position.";
    return false;
  }
  std::fstream file(system.databaseFile, std::ios::in | std::ios::out | std::ios::binary);
  if (!file) {
    message = "Cannot open database for writing.";
    return false;
  }
  file.seekp(recordOffset(section, slot), std::ios::beg);
  file.write(reinterpret_cast<const char*>(&record), sizeof(record));
  file.flush();
  if (!file) {
    message = "Database write failed.";
    return false;
  }
  Section& current = system.sections[section];
  const int oldId = current.records[slot].id;
  current.records[slot] = record;
  if (record.id >= current.nextId) current.nextId = record.id + 1;
  const char* action = record.id < 0 ? "Delete" : (oldId > 0 ? "Edit" : "Add");
  const int id = record.id < 0 ? -record.id : record.id;
  message = appendLog(system, action, section, id) ? "Changes saved." :
            "Changes saved, but the activity log could not be written.";
  return true;
}

void readRecentLog(const ManagementSystem& system, std::string lines[], int capacity,
                   int& count) {
  count = 0;
  if (capacity <= 0) return;
  std::ifstream input(system.logFile);
  std::string line;
  while (std::getline(input, line)) {
    if (count == capacity) {
      for (int i = 1; i < capacity; ++i) lines[i - 1] = lines[i];
      --count;
    }
    lines[count++] = line;
  }
}
