#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>
#include <new>

using namespace std;

// This companion lab demonstrates the module's console input and control flow.
// The management application itself continues to use FTXUI.
bool readInteger(const char* prompt, int minimum, int maximum, int& value) {
retry:
  cout << prompt;
  if (!(cin >> value)) {
    if (cin.eof()) return false;
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cout << "Enter a whole number.\n";
    goto retry;
  }
  cin.ignore(numeric_limits<streamsize>::max(), '\n');
  if (value < minimum || value > maximum) {
    cout << "Enter a value from " << minimum << " to " << maximum << ".\n";
    goto retry;
  }
  return true;
}

int factorial(int number);
int greatestCommonDivisor(int a, int b);

int factorial(int number) {
  if (number <= 1) return 1;
  return number * factorial(number - 1);
}

int greatestCommonDivisor(int a, int b) {
  if (b == 0) return a;
  return greatestCommonDivisor(b, a % b);
}

// Bounded C-string copying and concatenation using pointers.
bool copyText(char* destination, int capacity, const char* source) {
  if (capacity <= 0 || static_cast<int>(strlen(source)) >= capacity) return false;
  while (*source != '\0') *destination++ = *source++;
  *destination = '\0';
  return true;
}

bool appendText(char* destination, int capacity, const char* source) {
  int length = static_cast<int>(strlen(destination));
  if (length >= capacity) return false;
  return copyText(destination + length, capacity - length, source);
}

void workloadExercise() {
  int classes, minutes;
  if (!readInteger("Classes per week (0-50): ", 0, 50, classes) ||
      !readInteger("Minutes per class (1-480): ", 1, 480, minutes)) return;
  int total = classes * minutes;
  double hours = static_cast<double>(total) / 60;
  cout << fixed << setprecision(2) << "Weekly teaching hours: " << hours << '\n';
  cout << "Whole hours and remaining minutes: " << total / 60 << "h "
       << total % 60 << "m\n";
  cout << "Load: " << (classes == 0 ? "none" : "scheduled") << '\n';
  cout << "Size of int: " << sizeof(int) << " bytes\n";
}

void attendanceExercise() {
  int absences, threshold;
  if (!readInteger("Recorded absences (0-100): ", 0, 100, absences) ||
      !readInteger("Review threshold (1-100): ", 1, 100, threshold)) return;
  if (absences == 0) {
    cout << "No absences recorded.\n";
  } else if (absences >= threshold) {
    if (absences == threshold) cout << "At the review threshold.\n";
    else cout << "Above the review threshold.\n";
  } else {
    cout << "Below the review threshold.\n";
  }
  cout << "Review flag: " << (absences >= threshold && absences > 0) << '\n';
}

void scheduleExercise() {
  const char* days[5] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday"};
  int minutes[5] = {};
  int dayMask = 0;
  for (int day = 0; day < 5; ++day) {
    if (!readInteger(days[day], 0, 480, minutes[day])) return;
    if (minutes[day] > 0) dayMask |= 1 << day;
  }
  int total = 0, day = 0;
  do {
    if (minutes[day] == 0) {
      ++day;
      continue;
    }
    total += minutes[day];
    ++day;
  } while (day < 5);
  cout << "Scheduled days: ";
  for (int i = 0; i < 5; ++i)
    if (dayMask & (1 << i)) cout << days[i] << ' ';
  cout << "\nTotal minutes: " << total << '\n';
}

void allocationExercise() {
  int count;
  if (!readInteger("Number of sessions (1-30): ", 1, 30, count)) return;
  int* minutes = new (nothrow) int[count];
  if (minutes == nullptr) {
    cerr << "Allocation failed.\n";
    return;
  }
  int total = 0;
  for (int i = 0; i < count; ++i) {
    if (!readInteger("Session minutes (1-480): ", 1, 480, minutes[i])) {
      delete[] minutes;
      return;
    }
    total += *(minutes + i);
  }
  cout << "Average minutes: " << static_cast<double>(total) / count << '\n';
  delete[] minutes;
}

void stringExercise() {
  char first[40] = {}, second[40] = {}, full[80] = {};
  cout << "First name: ";
  if (!cin.getline(first, sizeof(first))) {
    if (!cin.eof()) {
      cin.clear();
      cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    cout << "Name too long or input ended.\n";
    return;
  }
  cout << "Last name: ";
  if (!cin.getline(second, sizeof(second))) {
    if (!cin.eof()) {
      cin.clear();
      cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    cout << "Name too long or input ended.\n";
    return;
  }
  if (copyText(full, sizeof(full), first) && appendText(full, sizeof(full), " ") &&
      appendText(full, sizeof(full), second))
    cout << "Full name: " << full << '\n';
  cout << "Names equal: " << (strcmp(first, second) == 0) << '\n';
}

int main() {
  int choice = -1;
  do {
    cout << "\nCourse practice lab\n"
            "1. Teaching workload arithmetic\n"
            "2. Attendance decisions\n"
            "3. Weekly schedule and loops\n"
            "4. Dynamic session array\n"
            "5. C-string operations\n"
            "6. Recursive factorial and GCD\n"
            "0. Exit\n";
    if (!readInteger("Choice: ", 0, 6, choice)) break;
    switch (choice) {
      case 1: workloadExercise(); break;
      case 2: attendanceExercise(); break;
      case 3: scheduleExercise(); break;
      case 4: allocationExercise(); break;
      case 5: stringExercise(); break;
      case 6: {
        int n, a, b;
        if (!readInteger("Factorial input (0-12): ", 0, 12, n) ||
            !readInteger("First GCD input (1-10000): ", 1, 10000, a) ||
            !readInteger("Second GCD input (1-10000): ", 1, 10000, b)) return 0;
        cout << "Factorial: " << factorial(n) << "\nGCD: "
             << greatestCommonDivisor(a, b) << '\n';
        break;
      }
      case 0: break;
    }
  } while (choice != 0);
  return 0;
}
