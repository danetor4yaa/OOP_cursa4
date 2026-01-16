#ifndef CONSOLEUI_H
#define CONSOLEUI_H

#include "../core/PhoneBook.h"
#include "../storage/FileStorage.h"
#include <memory>
#include <string>

class ConsoleUI {
private:
    PhoneBook phoneBook;
    std::unique_ptr<FileStorage> storage;
    bool running;

public:
    ConsoleUI(const std::string& filename = "data/contacts.txt");
    void run();

private:
    void showMainMenu();
    void handleMainMenuChoice(int choice);
    void addContact();
    void removeContact();
    void editContact();
    void searchContacts();  // Добавить эту декларацию
    void showAllContacts();
    void showSearchMenu();
    void handleSearch();
    void printContact(const Contact& contact) const;
    void printContacts(const std::vector<Contact>& contacts) const;
    Contact inputContact(bool forEdit = false);
    std::string inputPhoneNumbers();
    void printContactsWithNumbers(const std::vector<Contact>& contacts) const;
    Contact inputContactWithDefaults(const Contact& defaultContact);
    void clearScreen();
    void waitForEnter();
};

#endif