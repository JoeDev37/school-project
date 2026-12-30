#include "system.h"

#include <cstdio>
#include <fstream>
#include <iostream>

int failures = 0;

void check(bool condition, const char* description) {
  if (!condition) {
    std::cerr << "FAIL: " << description << '\n';
    ++failures;
  }
}

int main() {
  const char* prefix = "ims_test_database";
  std::remove("ims_test_database.dat");
  std::remove("ims_test_database.dat.tmp");
  std::remove("ims_test_database.log");
  ManagementSystem system;
  initializeSystem(system, prefix);
  std::string message;
  check(loadDatabase(system, message), "create database");

  Record instructor = {};
  instructor.id = 1;
  check(copyField(instructor.fields[0], "Ada", FIELD_SIZE), "copy name");
  copyField(instructor.fields[1], "Computing", FIELD_SIZE);
  copyField(instructor.fields[2], "ada@example.edu", FIELD_SIZE);
  check(!copyField(instructor.fields[0], "too long", 3), "reject overflowing field");
  check(validateRecord(system, 0, 0, instructor, message), "validate instructor");
  check(saveRecord(system, 0, 0, instructor, message), "save instructor");
  check(!validateRecord(system, 0, 1, instructor, message), "reject duplicate name");

  Record absence = {};
  absence.id = 1;
  copyField(absence.fields[0], "Missing", FIELD_SIZE);
  copyField(absence.fields[1], "2026-12-29", FIELD_SIZE);
  copyField(absence.fields[2], "Leave", FIELD_SIZE);
  check(!validateRecord(system, 3, 0, absence, message), "reject unknown instructor");
  copyField(absence.fields[0], "Ada", FIELD_SIZE);
  check(validateRecord(system, 3, 0, absence, message), "validate absence");
  check(saveRecord(system, 3, 0, absence, message), "save absence");
  check(!canRemoveKey(system, 0, 0, message), "protect referenced instructor");

  ManagementSystem reloaded;
  initializeSystem(reloaded, prefix);
  check(loadDatabase(reloaded, message), "reload database");
  check(findRecordById(reloaded.sections[0], 1) == 0, "find persisted instructor");
  Record diskRecord = {};
  check(readStoredRecord(reloaded, 0, 0, diskRecord, message) && diskRecord.id == 1,
        "random-access read");
  check(countAllRecords(reloaded, 0) == 2, "recursive total");
  check(greatestCommonDivisor(12, 8) == 4, "recursive GCD");
  absence.id = -absence.id;
  check(saveRecord(reloaded, 3, 0, absence, message), "delete absence");
  check(canRemoveKey(reloaded, 0, 0, message), "allow unreferenced instructor");
  std::string lines[8];
  int count;
  readRecentLog(reloaded, lines, 8, count);
  check(count == 3, "sequential activity log");

  std::ofstream broken("ims_test_database.dat", std::ios::binary | std::ios::trunc);
  broken << "invalid";
  broken.close();
  check(!loadDatabase(reloaded, message), "reject corrupt database");

  std::remove("ims_test_database.dat");
  std::remove("ims_test_database.dat.tmp");
  std::remove("ims_test_database.log");
  if (failures == 0) std::cout << "All tests passed.\n";
  return failures == 0 ? 0 : 1;
}
