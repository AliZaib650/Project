// ============================================================
// Information about the file and the project
// ============================================================
//  CampusPulse - Campus Event Management System
//  CS-110 Fundamentals of Computer Programming (console version)
// ============================================================
//
//  Students can view, search and save campus events.
//  Society organizers can log in to add or remove their own events.
//  The admin can log in to add or delete organizer accounts.
//
//  Data is kept in three text files in the same folder as the program:
//     events.txt      - the list of events
//     saved.txt       - which student saved which event
//     organizers.txt  - society names and organizer passwords
#include <iostream>
#include <fstream>
#include <string>
#include <cctype>
using namespace std;

// ---------- structures ----------

// One campus event
struct Event {
    int id;              // unique number of the event
    string title;
    string society;      // the society that organizes the event
    string date;         // written like 2026-12-10
    string venue;
};

// One "student saved this event" record
struct SavedEvent {
    string registrationNumber;   // the student who saved the event
    int eventId;                 // the id of the saved event
};

// One organizer account (one per society)
struct Organizer {
    string society;
    string password;
};

// ---------- global data ----------

// the most items each list can hold
const int MAX_EVENTS = 100;
Event events[MAX_EVENTS];               // all events
int eventCount = 0;                     // how many events are stored
int nextEventId = 1;                    // the id the next new event will get

string todayDate;                       // typed by the user when the program starts

// ---------- function prototypes ----------
void readNumber(int &number);
string toLowerCase(string text);


// ============================================================
//  Helper functions
// ============================================================

// Reads a whole number from the user.
// If the user types letters, it asks again until a number is typed.
// "number" is passed by reference, so the typed value goes into the caller's variable.
void readNumber(int &number) {
    cin >> number;
    while (cin.fail()) {
        cin.clear();                    // clear the error state
        cin.ignore(1000, '\n');         // throw away the wrong input
        cout << "Please enter a number: ";
        cin >> number;
    }
    cin.ignore(1000, '\n');             // remove the Enter key left in the input
}

// Returns the text with all letters changed to small letters,
// so that capital letters are ignored when comparing text.
string toLowerCase(string text) {
    for (int i = 0; i < text.length(); i++)
        text[i] = tolower(text[i]);
    return text;
}

int main()
{
    cout <<"==============================================\n";
    cout<< "Welcome to Campus-Pulse console Window for you\nNever miss an event with Campus-Pulse" << endl;
    cout <<"==============================================\n";

}
