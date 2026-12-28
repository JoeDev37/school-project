#include <iostream>
#include <ostream>
using namespace std;

int main() {

  int userInput;

  cout<< "========================================" <<endl;
  cout<< "     INSTRUCTOR MANAGEMENT SYSTEM       " <<endl;
  cout<< "========================================" <<endl <<endl;

  cout<< "Welcome!" <<endl <<endl;

  cout<< "1. Instructor Management" <<endl;
  cout<< "2. Course Management" <<endl;
  cout<< "3. Class Management" <<endl;
  cout<< "4. Absence Management" <<endl;
  cout<< "5. Makeup Class Management" <<endl;
  cout<< "6. Disciplinary Records" <<endl;
  cout<< "7. Reports" <<endl;
  cout<< "0. Exit" <<endl <<endl;

  cout<< "----------------------------------------" <<endl <<endl;

  cout<< "Enter your choice: ";
  cin >> userInput;

  cout<< userInput;

  return 0;  
}
