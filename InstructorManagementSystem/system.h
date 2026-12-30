#ifndef INSTRUCTOR_SYSTEM_H
#define INSTRUCTOR_SYSTEM_H

#include <string>

const int SECTION_COUNT = 6;
const int FIELD_COUNT = 3;
const int FIELD_SIZE = 80;
const int MAX_RECORDS = 100;

// A negative ID marks a deleted slot. Zero marks an unused slot.
struct Record {
  int id;
  char fields[FIELD_COUNT][FIELD_SIZE];
};

struct Section {
  const char* title;
  const char* labels[FIELD_COUNT];
  Record records[MAX_RECORDS];
  int nextId;
};

struct ManagementSystem {
  Section sections[SECTION_COUNT];
  std::string databaseFile;
  std::string logFile;
};

void initializeSystem(ManagementSystem& system, const char* prefix);
bool loadDatabase(ManagementSystem& system, std::string& message);
bool saveRecord(ManagementSystem& system, int section, int slot,
                const Record& record, std::string& message);
int findFreeSlot(const Section& section);
int countRecords(const Section& section);
int findRecordById(const Section& section, int id);
bool readStoredRecord(const ManagementSystem& system, int section, int slot,
                      Record& record, std::string& message);
bool validateRecord(const ManagementSystem& system, int section, int slot,
                    const Record& record, std::string& message);
bool canRemoveKey(const ManagementSystem& system, int section, int slot,
                  std::string& message);
bool copyField(char* destination, const char* source, int capacity);
int greatestCommonDivisor(int a, int b);
int countAllRecords(const ManagementSystem& system, int section);
void readRecentLog(const ManagementSystem& system, std::string lines[], int capacity,
                   int& count);

#endif
