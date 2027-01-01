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

// Named callbacks use this shared interface state.
static ManagementSystem systemData;
static ScreenInteractive* screenPointer;
static int page = 0, section = 0, selectedSlot = 0;
static int homeSelection = 0, recordSelection = 0, actionSelection = 0;
static int deleteSelection = 0, visibleCount = 0;
static bool editing = false;
static int visibleSlots[MAX_RECORDS] = {};
static std::string form[FIELD_COUNT], searchText, notice, logLines[8];
static int logCount = 0;
static std::vector<std::string> homeItems, recordItems, reportLines;
static std::vector<std::string> actions{"Edit record", "Delete record", "Back"};
static std::vector<std::string> deleteItems{"Cancel", "Delete permanently"};
static Component homeMenu, recordMenu, actionMenu, deleteMenu;
static Component inputs[FIELD_COUNT], formButtons, reportBack, logBack;
static Component searchInput, searchButtons;

bool parseId(const std::string& valueText, int& result) {
  if (valueText.empty()) return false;
  int value = 0;
  const char* position = valueText.c_str();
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
  const char* position = value.c_str();
  while (*position != '\0') {
    if (*position != ' ' && *position != '\t') return true;
    ++position;
  }
  return false;
}

// Convert a nonnegative count or ID to text for the FTXUI interface.
std::string numberText(int value) {
  std::string result;
  do {
    char digit = '0' + value % 10;
    result = digit + result;
    value /= 10;
  } while (value > 0);
  return result;
}

void buildReport(const ManagementSystem& system, std::vector<std::string>& lines) {
  lines.clear();
  for (int i = 0; i < SECTION_COUNT; ++i)
    lines.push_back(std::string(system.sections[i].title) + ": " +
                    numberText(countRecords(system.sections[i])));
  lines.push_back("Total records: " + numberText(countAllRecords(system, 0)));
  int absences = countRecords(system.sections[3]);
  int makeups = countRecords(system.sections[4]);
  if (absences > 0 || makeups > 0) {
    int divisor = greatestCommonDivisor(makeups, absences);
    lines.push_back("Makeups / absences (reduced): " +
                    numberText(makeups / divisor) + " / " + numberText(absences / divisor));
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
  for (int i = 1; i < count; ++i) {
    int current = slots[i], j = i - 1;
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
    lines.push_back(std::string(name) + " | Classes: " + numberText(classes) +
                    " | Absences: " + numberText(absencesForInstructor));
  }
  delete[] slots;
}

void refreshRecords() {
  recordItems.clear();
  recordItems.push_back("+ Add record");
  recordItems.push_back("Find by ID");
  visibleCount = 0;
  for (int slot = 0; slot < MAX_RECORDS; ++slot) {
    const Record& record = systemData.sections[section].records[slot];
    if (record.id <= 0) continue;
    visibleSlots[visibleCount++] = slot;
    recordItems.push_back("#" + numberText(record.id) + "  " + record.fields[0] +
                          " | " + record.fields[1] + " | " + record.fields[2]);
  }
  recordItems.push_back("Back");
  recordSelection = 0;
}

void onHome() {
  notice.clear();
  if (homeSelection < SECTION_COUNT) {
    section = homeSelection;
    refreshRecords();
    page = 1;
  } else if (homeSelection == SECTION_COUNT) {
    buildReport(systemData, reportLines);
    page = 5;
  } else if (homeSelection == SECTION_COUNT + 1) {
    readRecentLog(systemData, logLines, 8, logCount);
    page = 7;
  } else {
    screenPointer->ExitLoopClosure()();
  }
}

void onRecord() {
  notice.clear();
  if (recordSelection == 0) {
    if (findFreeSlot(systemData.sections[section]) < 0) {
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
}

void onAction() {
  notice.clear();
  if (actionSelection == 0) {
    editing = true;
    for (int i = 0; i < FIELD_COUNT; ++i)
      form[i] = systemData.sections[section].records[selectedSlot].fields[i];
    page = 3;
  } else if (actionSelection == 1) {
    deleteSelection = 0;
    page = 4;
  } else {
    page = 1;
  }
}

void submitRecord() {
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
  Section& current = systemData.sections[section];
  int slot = editing ? selectedSlot : findFreeSlot(current);
  if (slot < 0 || (!editing && current.nextId == INT_MAX)) {
    notice = "No free slot or ID available.";
    return;
  }
  record.id = editing ? current.records[slot].id : current.nextId;
  if (!validateRecord(systemData, section, slot, record, notice)) return;
  if (saveRecord(systemData, section, slot, record, notice)) {
    refreshRecords();
    page = 1;
  }
}

void cancelForm() {
  notice.clear();
  page = editing ? 2 : 1;
}

void onDelete() {
  if (deleteSelection == 0) {
    page = 2;
    return;
  }
  if (!canRemoveKey(systemData, section, selectedSlot, notice)) return;
  Record record = systemData.sections[section].records[selectedSlot];
  record.id = -record.id;
  if (saveRecord(systemData, section, selectedSlot, record, notice)) {
    refreshRecords();
    page = 1;
  }
}

void backToHome() { page = 0; }

void cancelSearch() {
  notice.clear();
  page = 1;
}

void searchRecord() {
  int id = 0;
  if (!parseId(searchText, id)) {
    notice = "Enter a positive numeric ID.";
    return;
  }
  int slot = findRecordById(systemData.sections[section], id);
  if (slot < 0) {
    notice = "Record not found in this section.";
    return;
  }
  Record stored = {};
  if (!readStoredRecord(systemData, section, slot, stored, notice)) return;
  if (stored.id != id) {
    notice = "Database changed. Restart the program to reload it.";
    return;
  }
  selectedSlot = slot;
  actionSelection = 0;
  notice.clear();
  page = 2;
}

Element renderPage() {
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
        body.push_back(text(systemData.sections[section].title) | bold | color(Color::Cyan));
        body.push_back(text("Records: " + numberText(visibleCount) + " / " +
                            numberText(MAX_RECORDS)));
        body.push_back(separator());
        body.push_back(recordMenu->Render() | vscroll_indicator | yframe |
                       size(HEIGHT, LESS_THAN, 18));
        break;
      case 2: {
        const Record& record = systemData.sections[section].records[selectedSlot];
        body.push_back(text("Record #" + numberText(record.id)) | bold | color(Color::Cyan));
        for (int i = 0; i < FIELD_COUNT; ++i)
          body.push_back(text(std::string(systemData.sections[section].labels[i]) + ": " +
                              record.fields[i]));
        body.push_back(separator());
        body.push_back(actionMenu->Render());
        break;
      }
      case 3:
        body.push_back(text(editing ? "Edit record" : "Add record") | bold | color(Color::Cyan));
        body.push_back(text(systemData.sections[section].title));
        body.push_back(separator());
        for (int i = 0; i < FIELD_COUNT; ++i) {
          body.push_back(text(systemData.sections[section].labels[i]) | bold);
          body.push_back(inputs[i]->Render() | border);
        }
        body.push_back(formButtons->Render());
        break;
      case 4:
        body.push_back(text("Delete this record?") | bold | color(Color::Red));
        body.push_back(text(systemData.sections[section].records[selectedSlot].fields[0]));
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
    return vbox(body) | border | flex;
}

bool handleEvent(Event event) {
  if (event != Event::Escape) return false;
  notice.clear();
  switch (page) {
    case 0: screenPointer->ExitLoopClosure()(); break;
    case 3: cancelForm(); break;
    case 4: page = 2; break;
    case 2: page = 1; break;
    default: page = 0; break;
  }
  return true;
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
  initializeSystem(systemData, prefix);
  if (!loadDatabase(systemData, notice)) {
    std::cerr << notice << '\n';
    return 1;
  }

  ScreenInteractive screen = ScreenInteractive::Fullscreen();
  screenPointer = &screen;
  for (int i = 0; i < SECTION_COUNT; ++i) homeItems.push_back(systemData.sections[i].title);
  homeItems.push_back("Reports");
  homeItems.push_back("Activity log");
  homeItems.push_back("Exit");

  MenuOption homeOption, recordOption, actionOption, deleteOption;
  homeOption.on_enter = onHome;
  recordOption.on_enter = onRecord;
  actionOption.on_enter = onAction;
  deleteOption.on_enter = onDelete;
  homeMenu = Menu(&homeItems, &homeSelection, homeOption);
  recordMenu = Menu(&recordItems, &recordSelection, recordOption);
  actionMenu = Menu(&actions, &actionSelection, actionOption);
  deleteMenu = Menu(&deleteItems, &deleteSelection, deleteOption);

  inputs[0] = Input(&form[0], "Enter value");
  inputs[1] = Input(&form[1], "Enter value");
  inputs[2] = Input(&form[2], "Enter value");
  formButtons = Container::Horizontal({Button("Save", submitRecord), Button("Cancel", cancelForm)});
  Component formContainer = Container::Vertical({inputs[0], inputs[1], inputs[2], formButtons});
  reportBack = Button("Back to main menu", backToHome);
  logBack = Button("Back to main menu", backToHome);
  searchInput = Input(&searchText, "Record ID");
  searchButtons = Container::Horizontal({Button("Find", searchRecord), Button("Cancel", cancelSearch)});
  Component searchContainer = Container::Vertical({searchInput, searchButtons});
  Component pages = Container::Tab({homeMenu, recordMenu, actionMenu, formContainer,
                                    deleteMenu, reportBack, searchContainer, logBack}, &page);
  Component view = Renderer(pages, renderPage);
  Component app = CatchEvent(view, handleEvent);
  screen.Loop(app);
  return 0;
}
