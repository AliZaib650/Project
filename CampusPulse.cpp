// ============================================================
//  CampusPulse - Campus Event Management System
//  CS-110 Fundamentals of Computer Programming (console version)
// ============================================================
//
//  Students can view, search, save and register for campus events.
//  Society organizers can log in to add or remove their own events.
//  The admin can log in to add or delete organizer accounts.
//
//  Data is kept in four text files in the same folder as the program:
//     events.txt      - the list of events
//     saved.txt       - which student saved which event
//     registrations.txt - which student registered for which event
//     organizers.txt  - society names and organizer passwords
#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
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
    int timeSlot;        // 1 to 4, see slotName()
};

// One "student saved this event" record
struct SavedEvent {
    string registrationNumber;   // the student who saved the event
    int eventId;                 // the id of the saved event
};

// One "student registered for this event" record
// (saving is just a bookmark, registering means the student will attend)
struct Registration {
    string registrationNumber;   // the student who registered
    int eventId;                 // the id of the event they registered for
};

// One organizer account (one per society)
struct Organizer {
    string society;
    string password;
};

// ---------- menu options (so the switch is easier to read) ----------
enum MainMenu { VIEW_EVENTS = 1, SEARCH_EVENTS, SAVE_EVENT, MY_EVENTS, REGISTER_EVENT,
                MY_REGISTRATIONS, ORGANIZER_LOGIN, ADMIN_LOGIN, EXIT_PROGRAM };
enum OrganizerMenu { ADD_EVENT = 1, REMOVE_EVENT, VIEW_REGISTRATIONS, CHANGE_PASSWORD, LOGOUT };
enum AdminMenu { ADD_ORGANIZER = 1, DELETE_ORGANIZER, VIEW_ORGANIZERS, ADMIN_LOGOUT };

// ---------- global data ----------

// the most items each list can hold
const int MAX_EVENTS = 100;
const int MAX_SAVES = 100;
const int MAX_REGISTRATIONS = 100;
const int MAX_ORGANIZERS = 100;

Event events[MAX_EVENTS];               // all events
int eventCount = 0;                     // how many events are stored
int nextEventId = 1;                    // the id the next new event will get

SavedEvent savedEvents[MAX_SAVES];      // all saved events
int savedCount = 0;                     // how many saved records are stored

Registration registrations[MAX_REGISTRATIONS];   // all event registrations
int registrationCount = 0;                       // how many registrations are stored

Organizer organizers[MAX_ORGANIZERS];   // all organizer accounts
int organizerCount = 0;                 // how many organizers are stored

string todayDate;                       // automatically fetched when the program starts

// admin login details
const string ADMIN_USERNAME = "admin";
const string ADMIN_PASSWORD = "admin123";

// ---------- function prototypes ----------
void readNumber(int &number);
string toLowerCase(string text);
void loadFromFiles();
void saveToFiles();
void removeEventAt(int eventIndex);
void removeExpiredEvents();
void swapEvents(Event &first, Event &second);
string slotName(int slot);
bool slotIsTaken(string date, int slot);
void sortEventsByDate();
int findEventById(int eventId);
void showEvents(string searchText);
void saveEvent();
void showMySavedEvents();
void registerForEvent();
void showMyRegistrations();
void showOrganizerList();
int organizerLogin();
bool isValidDate(string date);
void readEventDetails(Event &newEvent, string societyName);
void addEvent(int organizerIndex);
void removeEvent(int organizerIndex);
void showEventRegistrations(int organizerIndex);
void changePassword(int organizerIndex);
void organizerMenu(int organizerIndex);
bool adminLogin();
void addOrganizer();
void deleteOrganizer();
void adminMenu();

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

// ============================================================
//  File handling
// ============================================================

// Reads events, saved events, registrations and organizers from their files into the arrays.
// If a file does not exist yet, that list simply stays empty.
void loadFromFiles() {
    // events.txt has 6 lines per event: id, title, society, date, venue, time slot
    ifstream eventsFile("events.txt");
    while (eventCount < MAX_EVENTS && eventsFile >> events[eventCount].id) {
        eventsFile.ignore(1000, '\n');              // skip the end of the id line
        getline(eventsFile, events[eventCount].title);
        getline(eventsFile, events[eventCount].society);
        getline(eventsFile, events[eventCount].date);
        getline(eventsFile, events[eventCount].venue);
        eventsFile >> events[eventCount].timeSlot;
        eventsFile.ignore(1000, '\n');

        // make sure new events never reuse an old id
        if (events[eventCount].id >= nextEventId)
            nextEventId = events[eventCount].id + 1;
        eventCount++;
    }
    eventsFile.close();

    // saved.txt has 2 lines per record: registration number, event id
    ifstream savedFile("saved.txt");
    while (savedCount < MAX_SAVES && getline(savedFile, savedEvents[savedCount].registrationNumber)) {
        savedFile >> savedEvents[savedCount].eventId;
        savedFile.ignore(1000, '\n');
        savedCount++;
    }
    savedFile.close();

    // registrations.txt has 2 lines per record: registration number, event id
    ifstream registrationsFile("registrations.txt");
    while (registrationCount < MAX_REGISTRATIONS
           && getline(registrationsFile, registrations[registrationCount].registrationNumber)) {
        registrationsFile >> registrations[registrationCount].eventId;
        registrationsFile.ignore(1000, '\n');
        registrationCount++;
    }
    registrationsFile.close();

    // organizers.txt has 2 lines per organizer: society, password
    ifstream organizersFile("organizers.txt");
    while (organizerCount < MAX_ORGANIZERS && getline(organizersFile, organizers[organizerCount].society)) {
        getline(organizersFile, organizers[organizerCount].password);
        organizerCount++;
    }
    organizersFile.close();
}

// Writes all four lists back to their files, in the same format they are read.
void saveToFiles() {
    ofstream eventsFile("events.txt");
    for (int i = 0; i < eventCount; i++)
        eventsFile << events[i].id << endl << events[i].title << endl << events[i].society << endl
                   << events[i].date << endl << events[i].venue << endl << events[i].timeSlot << endl;
    eventsFile.close();

    ofstream savedFile("saved.txt");
    for (int i = 0; i < savedCount; i++)
        savedFile << savedEvents[i].registrationNumber << endl << savedEvents[i].eventId << endl;
    savedFile.close();

    ofstream registrationsFile("registrations.txt");
    for (int i = 0; i < registrationCount; i++)
        registrationsFile << registrations[i].registrationNumber << endl << registrations[i].eventId << endl;
    registrationsFile.close();

    ofstream organizersFile("organizers.txt");
    for (int i = 0; i < organizerCount; i++)
        organizersFile << organizers[i].society << endl << organizers[i].password << endl;
    organizersFile.close();
}

// ============================================================
//  Events: sorting, searching and showing
// ============================================================

// Swaps two events. Both are passed by reference, so the real events in the array change.
void swapEvents(Event &first, Event &second) {
    Event temporary = first;
    first = second;
    second = temporary;
}

// Returns the written time of a time slot (1 to 4).
string slotName(int slot) {
    string names[4] = {"09:00-11:00", "11:00-13:00", "14:00-16:00", "16:00-18:00"};
    return names[slot - 1];
}

// Returns true if an event already exists on this date in this time slot.
bool slotIsTaken(string date, int slot) {
    for (int i = 0; i < eventCount; i++) {
        if (events[i].date == date && events[i].timeSlot == slot)
            return true;
    }
    return false;
}

// Sorts the events by date (earliest first) using bubble sort.
void sortEventsByDate() {
    for (int i = 0; i < eventCount - 1; i++) {
        for (int j = 0; j < eventCount - 1 - i; j++) {
            // dates look like 2026-12-10, so comparing them as text works
            if (events[j].date > events[j + 1].date
                || (events[j].date == events[j + 1].date && events[j].timeSlot > events[j + 1].timeSlot)) {
                swapEvents(events[j], events[j + 1]);
            }
        }
    }
}

// Looks for an event with this id.
// Returns its position in the events array, or -1 if there is no such event.
int findEventById(int eventId) {
    for (int i = 0; i < eventCount; i++)
        if (events[i].id == eventId) return i;
    return -1;
}

// Shows the upcoming events. Past events are skipped.
// If searchText is not empty, only events whose title or society is exactly
// the same as the search text are shown (capital letters do not matter).
void showEvents(string searchText) {
    int eventsFound = 0;
    for (int i = 0; i < eventCount; i++) {
        // skip events that have already finished
        if (events[i].date < todayDate)
            continue;
        // skip events that do not match the search
        if (searchText != "" && toLowerCase(events[i].title) != toLowerCase(searchText)
                             && toLowerCase(events[i].society) != toLowerCase(searchText))
            continue;

        cout << "ID: "<< events[i].id << " " << events[i].title << " (" << events[i].society << ")\n";
        cout << "   Date: " << events[i].date << "   Time: " << slotName(events[i].timeSlot) << "   Venue: " << events[i].venue << "\n";
        eventsFound++;
    }
    if (eventsFound == 0)
        cout << "No upcoming events found.\n";
}

// ============================================================
//  Student features
// ============================================================

// Lets a student save an upcoming event using the event's id.
void saveEvent() {
    string registrationNumber;
    int eventId;

    // the registration number cannot be empty
    do {
        cout << "Your registration number: ";
        getline(cin, registrationNumber);
    } while (registrationNumber == "");

    cout << "ID of the event to save: ";
    readNumber(eventId);

    // the event must exist, must not be finished, and there must be space in the list
    int eventIndex = findEventById(eventId);
    if (eventIndex == -1 || events[eventIndex].date < todayDate || savedCount == MAX_SAVES) {
        cout << "Cannot save that event.\n";
        if(eventIndex==-1)
        cout << "NO EVENT FOUND WITH THIS ID.";
        else if(events[eventIndex].date < todayDate)
        cout << "EVENT HAS PASSED.";
        else if(savedCount == MAX_SAVES)
        cout << "LIMIT REACHED. You cant save more than 100 events";
        return;
    }

    // the student cannot save the same event twice
    for (int i = 0; i < savedCount; i++) {
        if (savedEvents[i].registrationNumber == registrationNumber && savedEvents[i].eventId == eventId) {
            cout << "You already saved this event.\n";
            return;
        }
    }

    // add the new record at the end of the list
    savedEvents[savedCount].registrationNumber = registrationNumber;
    savedEvents[savedCount].eventId = eventId;
    savedCount++;
    saveToFiles();
    cout << "Event saved!\n";
}

// Shows all events saved by one student, with their date and venue.
void showMySavedEvents() {
    string registrationNumber;

    // the registration number cannot be empty
    do {
        cout << "Your registration number: ";
        getline(cin, registrationNumber);
    } while (registrationNumber == "");

    int savedFound = 0;
    for (int i = 0; i < savedCount; i++) {
        int eventIndex = findEventById(savedEvents[i].eventId);
        if (savedEvents[i].registrationNumber == registrationNumber && eventIndex != -1) {
            cout << "- "  << events[eventIndex].id << " " << events[eventIndex].title << "\n";
            cout << "  Date: " << events[eventIndex].date << "   Time: " << slotName(events[eventIndex].timeSlot)
             << "   Venue: " << events[eventIndex].venue << "\n";
            savedFound++;
        }
    }
    if (savedFound == 0)
        cout << "No saved events.\n";
}

// Lets a student register for an upcoming event using the event's id.
// This works like saveEvent(), but the record goes into the registrations list.
void registerForEvent() {
    string registrationNumber;
    int eventId;

    // the registration number cannot be empty
    do {
        cout << "Your registration number: ";
        getline(cin, registrationNumber);
    } while (registrationNumber == "");

    cout << "ID of the event to register for: ";
    readNumber(eventId);

    // the event must exist, must not be finished, and there must be space in the list
    int eventIndex = findEventById(eventId);
    if (eventIndex == -1 || events[eventIndex].date < todayDate || registrationCount == MAX_REGISTRATIONS) {
        cout << "Cannot register for that event.\n";
        if(eventIndex==-1)
        cout << "NO EVENT FOUND WITH THIS ID.";
        else if(events[eventIndex].date < todayDate)
        cout << "EVENT HAS PASSED.";
        else if( registrationCount == MAX_REGISTRATIONS)
        cout << "LIMIT REACHED. You cant register for more events";
        return;
    }

    // the student cannot register for the same event twice
    for (int i = 0; i < registrationCount; i++) {
        if (registrations[i].registrationNumber == registrationNumber && registrations[i].eventId == eventId) {
            cout << "You are already registered for this event.\n";
            return;
        }
    }

    // add the new record at the end of the list
    registrations[registrationCount].registrationNumber = registrationNumber;
    registrations[registrationCount].eventId = eventId;
    registrationCount++;
    saveToFiles();
    cout << "Registered for \"" << events[eventIndex].title << "\"!\n";
}

// Shows all events one student has registered for, with their date and venue.
void showMyRegistrations() {
    string registrationNumber;

    // the registration number cannot be empty
    do {
        cout << "Your registration number: ";
        getline(cin, registrationNumber);
    } while (registrationNumber == "");

    int registeredFound = 0;
    for (int i = 0; i < registrationCount; i++) {
        int eventIndex = findEventById(registrations[i].eventId);
        if (registrations[i].registrationNumber == registrationNumber && eventIndex != -1) {
            cout << "- " << events[eventIndex].title << " (" << events[eventIndex].society << ")\n";
            cout << "  Date: " << events[eventIndex].date << "   Time: " << slotName(events[eventIndex].timeSlot) << "   Venue: " << events[eventIndex].venue << "\n";
            registeredFound++;
        }
    }
    if (registeredFound == 0)
        cout << "You have not registered for any events.\n";
}

// ============================================================
//  Organizer features
// ============================================================

// Prints the numbered list of organizer societies.
void showOrganizerList() {
    for (int i = 0; i < organizerCount; i++)
        cout << i + 1 << ". " << organizers[i].society << "\n";
}

// Logs an organizer in. The organizer gets 3 attempts to type the password.
// Returns the organizer's position in the organizers array, or -1 if login fails.
int organizerLogin() {
    int organizerNumber;
    string enteredPassword;

    if (organizerCount == 0) {
        cout << "There are no organizers/Societies yet. Ask the admin to add one.\n";
        return -1;
    }

    showOrganizerList();
    cout << "Choose your society: ";
    readNumber(organizerNumber);
    if (organizerNumber < 1 || organizerNumber > organizerCount)
        return -1;

    for (int attempt = 1; attempt <= 3; attempt++) {
        cout << "Password: ";
        getline(cin, enteredPassword);
        if (enteredPassword == organizers[organizerNumber - 1].password)
            return organizerNumber - 1;
        cout << "Wrong password. Attempts left: " << 3-attempt <<endl;
    }
    return -1;
}

// Returns true if the date is written as YYYY-MM-DD with a real month and day number.
bool isValidDate(string date) {
    if (date.length() != 10) return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) {
            if (date[i] != '-') return false;
        }
        else if (!isdigit(date[i])) return false;
    }
    string month = date.substr(5, 2);
    string day = date.substr(8, 2);
    return month >= "01" && month <= "12" && day >= "01" && day <= "31";
}

// Asks for the details of a new event and keeps asking until each one is valid.
// "newEvent" is passed by reference, so the typed values go into the real event.
void readEventDetails(Event &newEvent, string societyName) {
    // the title cannot be empty
    do {
        cout << "Title: ";
        getline(cin, newEvent.title);
    } while (newEvent.title == "");
    newEvent.society = societyName;

    // the date must look like YYYY-MM-DD and cannot be before today
    // the time slot must be 1 to 4, and no other event can use the same date and slot
    bool clash;
    do {
        do {
            cout << "Date (YYYY-MM-DD): ";
            getline(cin, newEvent.date);
        } while (!isValidDate(newEvent.date) || newEvent.date < todayDate);

        cout << "Time slots:\n";
        for (int slot = 1; slot <= 4; slot++)
            cout << "  " << slot << ". " << slotName(slot) << "\n";
        do {
            cout << "Choose a time slot (1-4): ";
            readNumber(newEvent.timeSlot);
        } while (newEvent.timeSlot < 1 || newEvent.timeSlot > 4);

        clash = slotIsTaken(newEvent.date, newEvent.timeSlot);
        if (clash)
            cout << "Another event already uses that date and time. Please choose again.\n";
    } while (clash);

    // the venue cannot be empty
    do {
        cout << "Venue: ";
        getline(cin, newEvent.venue);
    } while (newEvent.venue == "");
}

// Removes the event at this position, along with its saved and registration records.
void removeEventAt(int eventIndex) {
    int eventId = events[eventIndex].id;    // remember the id before shifting

    for (int i = eventIndex; i < eventCount - 1; i++)
     {   events[i] = events[i + 1];}
    eventCount--;

    int keepCount = 0;
    for (int i = 0; i < savedCount; i++)
     {  if (savedEvents[i].eventId != eventId)
            {savedEvents[keepCount] = savedEvents[i];
            keepCount++;}}
    savedCount = keepCount;

    int keepRegistrations = 0;
    for (int i = 0; i < registrationCount; i++)
        if (registrations[i].eventId != eventId)
            {registrations[keepRegistrations] = registrations[i];
            keepRegistrations++;}
    registrationCount = keepRegistrations;
}
// Deletes every event whose date is before today.
void removeExpiredEvents() {
    bool removedAny = false;
    int i = 0;
    while (i < eventCount) {
        if (events[i].date < todayDate) {
            removeEventAt(i);       // the next event moves into position i
            removedAny = true;
        }
        else
            i++;
    }
    if (removedAny)
        saveToFiles();
}

// Adds a new event for the logged-in organizer's society.
void addEvent(int organizerIndex) {
    if (eventCount == MAX_EVENTS) {
        cout << "The event list is full.\n";
        return;
    }

    // give the new event the next free id, then fill in the rest of its details
    events[eventCount].id = nextEventId;
    readEventDetails(events[eventCount], organizers[organizerIndex].society);
    eventCount++;
    nextEventId++;

    sortEventsByDate();     // keep the list in date order
    saveToFiles();
    cout << "Event added.\n";
}

// Removes one of the logged-in organizer's events, and every saved and registration record of it.
void removeEvent(int organizerIndex) {
    int eventId;

    // show this society's events so the organizer can see the ids
    showEvents(organizers[organizerIndex].society);
    cout << "ID of the event to remove: ";
    readNumber(eventId);

    // the event must exist and belong to this organizer's society
    int eventIndex = findEventById(eventId);
    if (eventIndex == -1 || events[eventIndex].society != organizers[organizerIndex].society) {
        cout << "Cant Remove Event. Retry using Valid ID.\n";
        return;
    }

    removeEventAt(eventIndex);

    saveToFiles();
    cout << "Event removed.\n";
}

// Shows who has registered for one of the logged-in organizer's events,
// together with the total number of registrations.
void showEventRegistrations(int organizerIndex) {
    int eventId;

    // show this society's events so the organizer can see the ids
    showEvents(organizers[organizerIndex].society);
    cout << "ID of the event to view registrations for: ";
    readNumber(eventId);

    // the event must exist and belong to this organizer's society
    int eventIndex = findEventById(eventId);
    if (eventIndex == -1 || events[eventIndex].society != organizers[organizerIndex].society) {
        cout << "You can only view registrations of your own society's events.\nTry Again with valid ID of your own Society.\n";
        return;
    }

    cout << "\nRegistrations for \"" << events[eventIndex].title << "\":\n";
    int registeredFound = 0;
    for (int i = 0; i < registrationCount; i++) {
        if (registrations[i].eventId == eventId) {
            registeredFound++;
            cout << registeredFound << ". " << registrations[i].registrationNumber << "\n";
        }
    }
    if (registeredFound == 0)
        cout << "No one has registered yet.\n";
    else
        cout << "Total registered: " << registeredFound << "\n";
}

// Lets the logged-in organizer change their own password.
void changePassword(int organizerIndex) {
    string newPassword;

    // the password cannot be empty
    do {
        cout << "New password: ";
        getline(cin, newPassword);
    } while (newPassword == "");

    organizers[organizerIndex].password = newPassword;
    saveToFiles();
    cout << "Password changed.\n";
}

// The menu shown after an organizer logs in.
void organizerMenu(int organizerIndex) {
    int organizerChoice;
    do {
        cout << "=========Campus Pulse=========\n";
        cout << "\n--- " << organizers[organizerIndex].society << " ---\n";
        cout << "1. Add event\n2. Remove event\n3. View registrations\n4. Change password\n5. Logout\n";
        cout << "Choice: ";
        readNumber(organizerChoice);

        if (organizerChoice == ADD_EVENT) addEvent(organizerIndex);
        else if (organizerChoice == REMOVE_EVENT) removeEvent(organizerIndex);
        else if (organizerChoice == VIEW_REGISTRATIONS) showEventRegistrations(organizerIndex);
        else if (organizerChoice == CHANGE_PASSWORD) changePassword(organizerIndex);
    } while (organizerChoice != LOGOUT);
}

// ============================================================
//  Admin features
// ============================================================

// Checks the admin username and password. The admin gets 3 attempts.
// Returns true if the login is correct.
bool adminLogin() {
    string enteredUsername, enteredPassword;
    for (int attempt = 1; attempt <= 3; attempt++) {
        cout << "Admin username: ";
        getline(cin, enteredUsername);
        cout << "Password: ";
        getline(cin, enteredPassword);
        if (enteredUsername == ADMIN_USERNAME && enteredPassword == ADMIN_PASSWORD)
            return true;
        cout << "Wrong username or password. Attempts left: " <<3-attempt <<"\n";
    }
    return false;
}

// Adds a new organizer account for a society.
void addOrganizer() {
    string societyName, organizerPassword;

    if (organizerCount == MAX_ORGANIZERS) {
        cout << "The organizer list is full.\n";
        return;
    }

    // the society name cannot be empty
    do {
        cout << "Society name: ";
        getline(cin, societyName);
    } while (societyName == "");

    // each society can have only one organizer account
    for (int i = 0; i < organizerCount; i++) {
        if (toLowerCase(organizers[i].society) == toLowerCase(societyName)) {
            cout << "That society already has an organizer.\n";
            return;
        }
    }

    // the password cannot be empty
    do {
        cout << "Password for the organizer: ";
        getline(cin, organizerPassword);
    } while (organizerPassword == "");

    organizers[organizerCount].society = societyName;
    organizers[organizerCount].password = organizerPassword;
    organizerCount++;
    saveToFiles();
    cout << "Organizer added.\n";
}

// Deletes an organizer account chosen from the numbered list.
// The society's events are not deleted.
void deleteOrganizer() {
    int organizerNumber;

    if (organizerCount == 0) {
        cout << "There are no organizers.\n";
        return;
    }

    showOrganizerList();
    cout << "Number of the organizer to delete: ";
    readNumber(organizerNumber);
    if (organizerNumber < 1 || organizerNumber > organizerCount) {
        cout << "Invalid number.\n";
        return;
    }

    // move every organizer after it one place to the left
    for (int i = organizerNumber - 1; i < organizerCount - 1; i++)
        organizers[i] = organizers[i + 1];
    organizerCount--;

    saveToFiles();
    cout << "Organizer deleted.\n";
}

// The menu shown after the admin logs in.
void adminMenu() {
    int adminChoice;
    do {
        cout << "=========Campus Pulse=========\n";
        cout << "\n--- ADMIN ---\n";
        cout << "1. Add organizer\n2. Delete organizer\n3. View organizers\n4. Logout\n";
        cout << "Choice: ";
        readNumber(adminChoice);

        if (adminChoice == ADD_ORGANIZER) addOrganizer();
        else if (adminChoice == DELETE_ORGANIZER) deleteOrganizer();
        else if (adminChoice == VIEW_ORGANIZERS) showOrganizerList();
    } while (adminChoice != ADMIN_LOGOUT);
}

// ============================================================
//  Main program
// ============================================================
int main()
{
    cout <<"==============================================\n";
    cout<< "Welcome to Campus-Pulse console Window for you\nNever miss an event with Campus-Pulse" << endl;
    cout <<"==============================================\n";

time_t now = time(0);
tm *ltm = localtime(&now);

char date[11];
strftime(date, sizeof(date), "%Y-%m-%d", ltm);

todayDate = date;

    loadFromFiles();    // load the saved data from the text files before the menu starts
    removeExpiredEvents();  

    int menuChoice;
    string searchText;

    // show the main menu again and again until the user chooses Exit
    do {
        cout << "\n=========Campus Pulse=========\n";
        cout <<"1. View events\n2. Search events\n3. Save an event\n";
        cout << "4. My saved events\n5. Register for an event\n6. My registrations\n";
        cout <<"Organizers Use only\n"<< "7. Organizer login\n" <<"Admin Use only\n"
        << "8. Admin login\n9. Exit\n";
        cout << "Choice: ";
        readNumber(menuChoice);

        switch (menuChoice) {
            case VIEW_EVENTS:
                showEvents("");             // an empty search shows every upcoming event
                break;
            case SEARCH_EVENTS:
                cout << "Search (full title or society name): ";
                getline(cin, searchText);
                showEvents(searchText);
                break;
            case SAVE_EVENT:
                saveEvent();
                break;
            case MY_EVENTS:
                showMySavedEvents();
                break;
            case REGISTER_EVENT:
                registerForEvent();
                break;
            case MY_REGISTRATIONS:
                showMyRegistrations();
                break;
            case ORGANIZER_LOGIN: {
                int organizerIndex = organizerLogin();
                if (organizerIndex != -1) organizerMenu(organizerIndex);
                break;
            }
            case ADMIN_LOGIN:
                if (adminLogin()) adminMenu();
                break;
            case EXIT_PROGRAM:
                cout << "Goodbye!\n";
                break;
            default:
                cout << "Invalid choice.\n";
        }
    } while (menuChoice != EXIT_PROGRAM);

    return 0;
}