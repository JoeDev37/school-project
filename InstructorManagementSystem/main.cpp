#include <ftxui/component/component.hpp>
#include <ftxui/component/component_options.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>

using namespace ftxui;

struct Record {
  std::array<std::string, 3> fields;
};

struct Section {
  std::string title;
  std::array<std::string, 3> labels;
  std::vector<Record> records;
};

int main() {
  std::array<Section, 6> sections{{
      {"Instructor Management", {"Name", "Department", "Email"}, {}},
      {"Course Management", {"Course code", "Course name", "Department"}, {}},
      {"Class Management", {"Class name", "Course code", "Instructor"}, {}},
      {"Absence Management", {"Instructor", "Date", "Reason"}, {}},
      {"Makeup Class Management", {"Class name", "Date", "Instructor"}, {}},
      {"Disciplinary Records", {"Instructor", "Date", "Details"}, {}},
  }};

  const std::filesystem::path dataFile = "instructor_records.txt";
  std::string notice;
  bool dataReadable = true;
  {
    std::ifstream input(dataFile);
    if (input) {
      int section;
      Record record;
      while (input >> section) {
        if (!(input >> std::quoted(record.fields[0])
                    >> std::quoted(record.fields[1])
                    >> std::quoted(record.fields[2])) ||
            section < 0 || section >= static_cast<int>(sections.size())) {
          dataReadable = false;
          break;
        }
        sections[section].records.push_back(record);
      }
      if (!input.eof() || input.bad()) dataReadable = false;
    } else {
      std::error_code error;
      if (std::filesystem::exists(dataFile, error) || error) dataReadable = false;
    }
    if (!dataReadable)
      notice = "Data file could not be fully read. Saving is disabled.";
  }

  auto saveData = [&]() {
    if (!dataReadable) {
      notice = "Saving disabled. Check instructor_records.txt and restart.";
      return false;
    }
    const auto temporary = dataFile.string() + ".tmp";
    std::ofstream output(temporary, std::ios::trunc);
    for (std::size_t i = 0; i < sections.size(); ++i)
      for (const auto& record : sections[i].records)
        output << i << ' ' << std::quoted(record.fields[0]) << ' '
               << std::quoted(record.fields[1]) << ' '
               << std::quoted(record.fields[2]) << '\n';
    output.close();
    if (!output) {
      notice = "Could not write the data file.";
      return false;
    }
    std::error_code error;
    std::filesystem::rename(temporary, dataFile, error);
    if (error) {
      notice = "Could not replace the data file: " + error.message();
      return false;
    }
    notice = "Changes saved.";
    return true;
  };

  auto screen = ScreenInteractive::Fullscreen();
  // Pages: home, records, actions, form, delete confirmation, reports.
  int page = 0, section = 0, selectedRecord = 0;
  int homeSelection = 0, recordSelection = 0, actionSelection = 0;
  int deleteSelection = 0;
  std::vector<std::string> homeItems;
  for (const auto& item : sections) homeItems.push_back(item.title);
  homeItems.push_back("Reports");
  homeItems.push_back("Exit");
  std::vector<std::string> recordItems;
  std::vector<std::string> actions{"Edit record", "Delete record", "Back"};
  std::vector<std::string> deleteItems{"Cancel", "Delete permanently"};
  std::array<std::string, 3> form;
  bool editing = false;

  auto refreshRecords = [&]() {
    recordItems.clear();
    recordItems.push_back("+ Add record");
    for (const auto& record : sections[section].records)
      recordItems.push_back(record.fields[0] + "  |  " + record.fields[1] +
                            "  |  " + record.fields[2]);
    recordItems.push_back("Back");
    recordSelection = 0;
  };

  MenuOption homeOption;
  homeOption.on_enter = [&]() {
    notice.clear();
    if (homeSelection < 6) {
      section = homeSelection;
      refreshRecords();
      page = 1;
    } else if (homeSelection == 6) {
      page = 5;
    } else {
      screen.ExitLoopClosure()();
    }
  };
  auto homeMenu = Menu(&homeItems, &homeSelection, homeOption);

  MenuOption recordOption;
  recordOption.on_enter = [&]() {
    notice.clear();
    if (recordSelection == 0) {
      editing = false;
      form = {};
      page = 3;
    } else if (recordSelection == static_cast<int>(recordItems.size()) - 1) {
      page = 0;
    } else {
      selectedRecord = recordSelection - 1;
      actionSelection = 0;
      page = 2;
    }
  };
  auto recordMenu = Menu(&recordItems, &recordSelection, recordOption);

  MenuOption actionOption;
  actionOption.on_enter = [&]() {
    if (actionSelection == 0) {
      editing = true;
      form = sections[section].records[selectedRecord].fields;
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
    for (const auto& field : form) {
      if (field.find_first_not_of(" \t") == std::string::npos) {
        notice = "Please complete all three fields.";
        return;
      }
    }
    auto& records = sections[section].records;
    const auto previous = records;
    if (editing) records[selectedRecord].fields = form;
    else records.push_back(Record{form});
    if (!saveData()) {
      records = previous;
      return;
    }
    refreshRecords();
    page = 1;
  };
  auto cancelForm = [&]() { notice.clear(); page = editing ? 2 : 1; };
  std::array<Component, 3> inputs{
      Input(&form[0], "Enter value"),
      Input(&form[1], "Enter value"),
      Input(&form[2], "Enter value")};
  auto formButtons = Container::Horizontal({Button("Save", submit), Button("Cancel", cancelForm)});
  auto formContainer = Container::Vertical({inputs[0], inputs[1], inputs[2], formButtons});

  MenuOption deleteOption;
  deleteOption.on_enter = [&]() {
    if (deleteSelection == 1) {
      auto& records = sections[section].records;
      const auto previous = records;
      records.erase(records.begin() + selectedRecord);
      if (!saveData()) {
        records = previous;
        return;
      }
      refreshRecords();
      page = 1;
    } else {
      page = 2;
    }
  };
  auto deleteMenu = Menu(&deleteItems, &deleteSelection, deleteOption);
  auto reportBack = Button("Back to main menu", [&]() { page = 0; });

  auto pages = Container::Tab(
      {homeMenu, recordMenu, actionMenu, formContainer, deleteMenu, reportBack}, &page);

  auto view = Renderer(pages, [&]() {
    Elements body;
    body.push_back(text(" INSTRUCTOR MANAGEMENT SYSTEM ") | bold |
                   color(Color::White) | bgcolor(Color::Blue));
    body.push_back(text(""));
    if (page == 0) {
      body.push_back(text("Main menu") | bold | color(Color::Cyan));
      body.push_back(text("Select a section to continue."));
      body.push_back(separator());
      body.push_back(homeMenu->Render());
    } else if (page == 1) {
      body.push_back(text(sections[section].title) | bold | color(Color::Cyan));
      body.push_back(text("Select a record to edit or delete it."));
      body.push_back(separator());
      body.push_back(recordMenu->Render() | vscroll_indicator | yframe |
                     size(HEIGHT, LESS_THAN, 18));
    } else if (page == 2) {
      body.push_back(text("Record actions") | bold | color(Color::Cyan));
      const auto& record = sections[section].records[selectedRecord];
      for (int i = 0; i < 3; ++i)
        body.push_back(text(sections[section].labels[i] + ": " + record.fields[i]));
      body.push_back(separator());
      body.push_back(actionMenu->Render());
    } else if (page == 3) {
      body.push_back(text(editing ? "Edit record" : "Add record") | bold | color(Color::Cyan));
      body.push_back(text(sections[section].title));
      body.push_back(separator());
      for (int i = 0; i < 3; ++i) {
        body.push_back(text(sections[section].labels[i]) | bold);
        body.push_back(inputs[i]->Render() | border);
      }
      body.push_back(formButtons->Render());
    } else if (page == 4) {
      body.push_back(text("Delete this record?") | bold | color(Color::Red));
      body.push_back(text(sections[section].records[selectedRecord].fields[0]));
      body.push_back(deleteMenu->Render());
    } else {
      body.push_back(text("Reports") | bold | color(Color::Cyan));
      body.push_back(separator());
      std::size_t total = 0;
      for (const auto& item : sections) {
        total += item.records.size();
        body.push_back(text(item.title + ": " + std::to_string(item.records.size())));
      }
      body.push_back(text("Total records: " + std::to_string(total)) | bold);
      body.push_back(reportBack->Render());
    }
    if (!notice.empty()) body.push_back(text(notice) | color(Color::Yellow));
    body.push_back(filler());
    body.push_back(separator());
    body.push_back(text(" Tab / arrows: navigate    Enter: select    Esc: back ") |
                   color(Color::GrayLight));
    return vbox(std::move(body)) | border | flex;
  });

  auto app = CatchEvent(view, [&](Event event) {
    if (event == Event::Escape) {
      notice.clear();
      if (page == 0) screen.ExitLoopClosure()();
      else if (page == 3) cancelForm();
      else if (page == 4) page = 2;
      else if (page == 2) page = 1;
      else page = 0;
      return true;
    }
    return false;
  });
  screen.Loop(app);
}
