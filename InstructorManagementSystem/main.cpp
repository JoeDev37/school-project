#include "system.h"

#include <ftxui/component/component.hpp>
#include <ftxui/component/component_options.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include <climits>
#include <cstring>
#include <iostream>
#include <new>
#include <string>
#include <vector>

using namespace ftxui;

// Parse a positive integer without overflowing or accepting partial input.
bool parseId(const std::string& text, int& result) {
  if (text.empty()) return false;
  int value = 0;
  const char* position = text.c_str();
  while (*position != '\0') {
    if (*position < '0' || *position > '9') return false;
    int digit = *position - '0';
    if (value > (INT_MAX - digit) / 10) return false;
    value = value * 10 + digit;
    ++position;
  }
  if (value == 0) return false;
  result = value;
  return true;
}

bool hasVisibleText(const std::string& value) {
  for (int i = 0; i < static_cast<int>(value.size()); ++i)
    if (value[i] != ' ' && value[i] != '\t') return true;
  return false;
}

// Build a report using a dynamically allocated list of instructor slot numbers.
void buildReport(const ManagementSystem& system, std::vector<std::string>& lines) {
  lines.clear();
  for (int i = 0; i < SECTION_COUNT; ++i) {
    lines.push_back(std::string(system.sections[i].title) + ": " +
                    std::to_string(countRecords(system.sections[i])));
  }
  lines.push_back("Total records: " + std::to_string(countAllRecords(system, 0)));
  int absences = countRecords(system.sections[3]);
  int makeups = countRecords(system.sections[4]);
  if (absences > 0 || makeups > 0) {
    int divisor = greatestCommonDivisor(makeups, absences);
    lines.push_back("Makeups / absences (reduced): " +
                    std::to_string(makeups / divisor) + " / " +
                    std::to_string(absences / divisor));
  }
  lines.push_back("Instructor workload (first 8 alphabetically)");
  int count = countRecords(system.sections[0]);
  if (count == 0) {
    lines.push_back("No instructors registered.");
    return;
  }
  int* slots = new (std::nothrow) int[count];
  if (slots == nullptr) {
    lines.push_back("Unable to allocate report memory.");
    return;
  }
  int index = 0;
  for (int slot = 0; slot < MAX_RECORDS; ++slot) {
    if (system.sections[0].records[slot].id <= 0) continue;
    slots[index++] = slot;
  }
  // Insertion sort the pointers' indices by instructor name.
  for (int i = 1; i < count; ++i) {
    int current = slots[i];
    int j = i - 1;
    while (j >= 0 && std::strcmp(system.sections[0].records[slots[j]].fields[0],
                                 system.sections[0].records[current].fields[0]) > 0) {
      slots[j + 1] = slots[j];
      --j;
    }
    slots[j + 1] = current;
  }
  for (int i = 0; i < count && i < 8; ++i) {
    const char* name = system.sections[0].records[slots[i]].fields[0];
    int classes = 0, absencesForInstructor = 0;
    for (int slot = 0; slot < MAX_RECORDS; ++slot) {
      const Record& classRecord = system.sections[2].records[slot];
      const Record& absence = system.sections[3].records[slot];
      if (classRecord.id > 0 && std::strcmp(classRecord.fields[2], name) == 0) ++classes;
      if (absence.id > 0 && std::strcmp(absence.fields[0], name) == 0) ++absencesForInstructor;
    }
    lines.push_back(std::string(name) + " | Classes: " + std::to_string(classes) +
                    " | Absences: " + std::to_string(absencesForInstructor));
  }
  delete[] slots;
}

int main(int argc, char* argv[]) {
  if (argc > 2) {
    std::cerr << "Usage: instructor_tui [database-prefix]\n";
    return 1;
  }
  if (argc == 2 && std::strcmp(argv[1], "--help") == 0) {
    std::cout << "Usage: instructor_tui [database-prefix]\n"
                 "Default prefix: instructor_database\n";
    return 0;
  }
  const char* prefix = argc == 2 ? argv[1] : "instructor_database";
  if (prefix[0] == '\0') {
    std::cerr << "Database prefix cannot be empty.\n";
    return 1;
  }

  ManagementSystem system;
  initializeSystem(system, prefix);
  std::string notice;
  if (!loadDatabase(system, notice)) {
    std::cerr << notice << '\n';
    return 1;
  }

  auto screen = ScreenInteractive::Fullscreen();
  // Home, records, actions, form, delete confirmation, report, search, activity.
  int page = 0, section = 0, selectedSlot = 0;
  int homeSelection = 0, recordSelection = 0, actionSelection = 0;
  int deleteSelection = 0;
  bool editing = false;
  int visibleSlots[MAX_RECORDS] = {};
  int visibleCount = 0;
  std::string form[FIELD_COUNT], searchText;
  std::vector<std::string> homeItems, recordItems, reportLines;
  std::string logLines[8];
  int logCount = 0;
  for (int i = 0; i < SECTION_COUNT; ++i) homeItems.push_back(system.sections[i].title);
  homeItems.push_back("Reports");
  homeItems.push_back("Activity log");
  homeItems.push_back("Exit");
  std::vector<std::string> actions{"Edit record", "Delete record", "Back"};
  std::vector<std::string> deleteItems{"Cancel", "Delete permanently"};

  auto refreshRecords = [&]() {
    recordItems.clear();
    recordItems.push_back("+ Add record");
    recordItems.push_back("Find by ID");
    visibleCount = 0;
    for (int slot = 0; slot < MAX_RECORDS; ++slot) {
      const Record& record = system.sections[section].records[slot];
      if (record.id <= 0) continue;
      visibleSlots[visibleCount++] = slot;
      recordItems.push_back("#" + std::to_string(record.id) + "  " + record.fields[0] +
                            " | " + record.fields[1] + " | " + record.fields[2]);
    }
    recordItems.push_back("Back");
    recordSelection = 0;
  };

  MenuOption homeOption;
  homeOption.on_enter = [&]() {
    notice.clear();
    if (homeSelection < SECTION_COUNT) {
      section = homeSelection;
      refreshRecords();
      page = 1;
    } else if (homeSelection == SECTION_COUNT) {
      buildReport(system, reportLines);
      page = 5;
    } else if (homeSelection == SECTION_COUNT + 1) {
      readRecentLog(system, logLines, 8, logCount);
      page = 7;
    } else {
      screen.ExitLoopClosure()();
    }
  };
  auto homeMenu = Menu(&homeItems, &homeSelection, homeOption);

  MenuOption recordOption;
  recordOption.on_enter = [&]() {
    notice.clear();
    if (recordSelection == 0) {
      if (findFreeSlot(system.sections[section]) < 0) {
        notice = "This section is full.";
        return;
      }
      editing = false;
      for (int i = 0; i < FIELD_COUNT; ++i) form[i].clear();
      page = 3;
    } else if (recordSelection == 1) {
      searchText.clear();
      page = 6;
    } else if (recordSelection == visibleCount + 2) {
      page = 0;
    } else {
      selectedSlot = visibleSlots[recordSelection - 2];
      actionSelection = 0;
      page = 2;
    }
  };
  auto recordMenu = Menu(&recordItems, &recordSelection, recordOption);

  MenuOption actionOption;
  actionOption.on_enter = [&]() {
    notice.clear();
    if (actionSelection == 0) {
      editing = true;
      for (int i = 0; i < FIELD_COUNT; ++i)
        form[i] = system.sections[section].records[selectedSlot].fields[i];
      page = 3;
    } else if (actionSelection == 1) {
      deleteSelection = 0;
      page = 4;
    } else {
      page = 1;
    }
  };
  auto actionMenu = Menu(&actions, &actionSelection, actionOption);

  auto submit = [&]() {
    Record record = {};
    for (int i = 0; i < FIELD_COUNT; ++i) {
      if (!hasVisibleText(form[i])) {
        notice = "Please complete all fields.";
        return;
      }
      if (!copyField(record.fields[i], form[i].c_str(), FIELD_SIZE)) {
        notice = "Each field must contain fewer than 80 bytes.";
        return;
      }
    }
    Section& current = system.sections[section];
    int slot = editing ? selectedSlot : findFreeSlot(current);
    if (slot < 0 || (!editing && current.nextId == INT_MAX)) {
      notice = "No free slot or ID available.";
      return;
    }
    record.id = editing ? current.records[slot].id : current.nextId;
    if (!validateRecord(system, section, slot, record, notice)) return;
    if (saveRecord(system, section, slot, record, notice)) {
      refreshRecords();
      page = 1;
    }
  };
  auto cancelForm = [&]() { notice.clear(); page = editing ? 2 : 1; };
  Component inputs[FIELD_COUNT] = {
      Input(&form[0], "Enter value"), Input(&form[1], "Enter value"),
      Input(&form[2], "Enter value")};
  auto formButtons = Container::Horizontal({Button("Save", submit), Button("Cancel", cancelForm)});
  auto formContainer = Container::Vertical({inputs[0], inputs[1], inputs[2], formButtons});

  MenuOption deleteOption;
  deleteOption.on_enter = [&]() {
    if (deleteSelection == 0) {
      page = 2;
      return;
    }
    if (!canRemoveKey(system, section, selectedSlot, notice)) return;
    Record record = system.sections[section].records[selectedSlot];
    record.id = -record.id;
    if (saveRecord(system, section, selectedSlot, record, notice)) {
      refreshRecords();
      page = 1;
    }
  };
  auto deleteMenu = Menu(&deleteItems, &deleteSelection, deleteOption);
  auto reportBack = Button("Back to main menu", [&]() { page = 0; });
  auto logBack = Button("Back to main menu", [&]() { page = 0; });

  auto search = [&]() {
    int id = 0;
    if (!parseId(searchText, id)) {
      notice = "Enter a positive numeric ID.";
      return;
    }
    int slot = findRecordById(system.sections[section], id);
    if (slot < 0) {
      notice = "Record not found in this section.";
      return;
    }
    Record stored = {};
    if (!readStoredRecord(system, section, slot, stored, notice)) return;
    if (stored.id != id) {
      notice = "Database changed. Restart the program to reload it.";
      return;
    }
    selectedSlot = slot;
    actionSelection = 0;
    notice.clear();
    page = 2;
  };
  auto searchInput = Input(&searchText, "Record ID");
  auto searchButtons = Container::Horizontal({
      Button("Find", search), Button("Cancel", [&]() { notice.clear(); page = 1; })});
  auto searchContainer = Container::Vertical({searchInput, searchButtons});

  auto pages = Container::Tab({homeMenu, recordMenu, actionMenu, formContainer,
                               deleteMenu, reportBack, searchContainer, logBack}, &page);
  auto view = Renderer(pages, [&]() {
    Elements body;
    body.push_back(text(" INSTRUCTOR MANAGEMENT SYSTEM ") | bold |
                   color(Color::White) | bgcolor(Color::Blue));
    body.push_back(text(""));
    switch (page) {
      case 0:
        body.push_back(text("Main menu") | bold | color(Color::Cyan));
        body.push_back(text("Select a section to continue."));
        body.push_back(separator());
        body.push_back(homeMenu->Render());
        break;
      case 1:
        body.push_back(text(system.sections[section].title) | bold | color(Color::Cyan));
        body.push_back(text("Records: " + std::to_string(visibleCount) + " / " +
                            std::to_string(MAX_RECORDS)));
        body.push_back(separator());
        body.push_back(recordMenu->Render() | vscroll_indicator | yframe |
                       size(HEIGHT, LESS_THAN, 18));
        break;
      case 2: {
        const Record& record = system.sections[section].records[selectedSlot];
        body.push_back(text("Record #" + std::to_string(record.id)) | bold | color(Color::Cyan));
        for (int i = 0; i < FIELD_COUNT; ++i)
          body.push_back(text(std::string(system.sections[section].labels[i]) + ": " +
                              record.fields[i]));
        body.push_back(separator());
        body.push_back(actionMenu->Render());
        break;
      }
      case 3:
        body.push_back(text(editing ? "Edit record" : "Add record") | bold | color(Color::Cyan));
        body.push_back(text(system.sections[section].title));
        body.push_back(separator());
        for (int i = 0; i < FIELD_COUNT; ++i) {
          body.push_back(text(system.sections[section].labels[i]) | bold);
          body.push_back(inputs[i]->Render() | border);
        }
        body.push_back(formButtons->Render());
        break;
      case 4:
        body.push_back(text("Delete this record?") | bold | color(Color::Red));
        body.push_back(text(system.sections[section].records[selectedSlot].fields[0]));
        body.push_back(deleteMenu->Render());
        break;
      case 5:
        body.push_back(text("Reports") | bold | color(Color::Cyan));
        body.push_back(separator());
        for (const auto& line : reportLines) body.push_back(text(line));
        body.push_back(reportBack->Render());
        break;
      case 6:
        body.push_back(text("Find by ID") | bold | color(Color::Cyan));
        body.push_back(searchInput->Render() | border);
        body.push_back(searchButtons->Render());
        break;
      case 7:
        body.push_back(text("Recent activity") | bold | color(Color::Cyan));
        body.push_back(separator());
        if (logCount == 0) body.push_back(text("No activity recorded yet."));
        for (int i = 0; i < logCount; ++i) body.push_back(text(logLines[i]));
        body.push_back(logBack->Render());
        break;
    }
    if (!notice.empty()) body.push_back(text(notice) | color(Color::Yellow));
    body.push_back(filler());
    body.push_back(separator());
    body.push_back(text(" Tab / arrows: navigate    Enter: select    Esc: back ") | color(Color::GrayLight));
    return vbox(std::move(body)) | border | flex;
  });

  auto app = CatchEvent(view, [&](Event event) {
    if (event != Event::Escape) return false;
    notice.clear();
    switch (page) {
      case 0: screen.ExitLoopClosure()(); break;
      case 3: cancelForm(); break;
      case 4: page = 2; break;
      case 2: page = 1; break;
      default: page = 0; break;
    }
    return true;
  });
  screen.Loop(app);
  return 0;
}
