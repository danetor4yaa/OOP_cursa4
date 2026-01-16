#include "ConsoleUI.h"
#include "../utils/StringUtils.h"
#include "../validation/Validator.h"
#include <iostream>
#include <limits>
#include <algorithm>

ConsoleUI::ConsoleUI(const std::string& filename) 
    : storage(std::make_unique<FileStorage>(filename)), running(true) {
    
    // Загрузка контактов из файла
    auto loadedContacts = storage->load();
    for (const auto& contact : loadedContacts) {
        phoneBook.addContact(contact);
    }
    
    std::cout << "Phone book loaded. Contacts: " 
              << phoneBook.getContactCount() << std::endl;
}

void ConsoleUI::run() {
    // Главный цикл программы
    while (running) {
        showMainMenu();
        int choice = StringUtils::readInt("Choose action: ");
        handleMainMenuChoice(choice);
    }
}

void ConsoleUI::showMainMenu() {
    clearScreen();
    std::cout << "=== PHONE BOOK ===" << std::endl;
    std::cout << "1. Show all contacts" << std::endl;
    std::cout << "2. Add contact" << std::endl;
    std::cout << "3. Delete contact" << std::endl;
    std::cout << "4. Edit contact" << std::endl;
    std::cout << "5. Search contacts" << std::endl;
    std::cout << "6. Sort by first name" << std::endl;
    std::cout << "7. Sort by last name" << std::endl;
    std::cout << "8. Sort by email" << std::endl;
    std::cout << "0. Exit" << std::endl;
    std::cout << "==================" << std::endl;
}

void ConsoleUI::handleMainMenuChoice(int choice) {
    // Обработка выбора в главном меню
    switch (choice) {
        case 1: showAllContacts(); break;
        case 2: addContact(); break;
        case 3: removeContact(); break;
        case 4: editContact(); break;
        case 5: handleSearch(); break;
        case 6: 
            phoneBook.sortByFirstName();
            std::cout << "Contacts sorted by first name!" << std::endl;
            showAllContacts();
            break;
        case 7: 
            phoneBook.sortByLastName();
            std::cout << "Contacts sorted by last name!" << std::endl;
            showAllContacts();
            break;
        case 8: 
            phoneBook.sortByEmail();
            std::cout << "Contacts sorted by email!" << std::endl;
            showAllContacts();
            break;
        case 0: 
            running = false;
            storage->save(phoneBook.getAllContacts());
            std::cout << "Data saved. Goodbye!" << std::endl;
            break;
        default:
            std::cout << "Invalid choice!" << std::endl;
            waitForEnter();
    }
}

void ConsoleUI::addContact() {
    clearScreen();
    std::cout << "=== ADD CONTACT ===" << std::endl;
    
    // Создание нового контакта
    Contact contact = inputContact(false);

    // Добавление контакта в телефонную книгу
    if (phoneBook.addContact(contact)) {
        std::cout << "Contact added successfully!" << std::endl;
        storage->save(phoneBook.getAllContacts());
    } else {
        std::cout << "Error: Could not add contact. Check the data or email might be duplicate." << std::endl;
    }
    
    waitForEnter();
}

void ConsoleUI::removeContact() {
    clearScreen();
    std::cout << "=== DELETE CONTACT ===" << std::endl;
    
    // Показ всех контактов с номерами
    const auto& contacts = phoneBook.getAllContacts();
    if (contacts.empty()) {
        std::cout << "Phone book is empty. Nothing to delete." << std::endl;
        waitForEnter();
        return;
    }
    
    std::cout << "All contacts:" << std::endl;
    printContactsWithNumbers(contacts);
    
    // Запрос номера контакта для удаления
    int contactNumber = StringUtils::readInt("Enter contact number to delete (0 to cancel): ");
    
    if (contactNumber == 0) {
        std::cout << "Deletion cancelled." << std::endl;
        waitForEnter();
        return;
    }
    
    // Проверка валидности номера
    if (contactNumber < 1 || contactNumber > static_cast<int>(contacts.size())) {
        std::cout << "Invalid contact number!" << std::endl;
        waitForEnter();
        return;
    }
    
    // Email выбранного контакта
    const Contact& contactToDelete = contacts[contactNumber - 1];
    std::string email = contactToDelete.getEmail();
    
    // Подтверждение удаления
    std::cout << "You are about to delete this contact:" << std::endl;
    printContact(contactToDelete);
    std::cout << std::endl;
    
    std::string confirmation = StringUtils::readLine("Are you sure? (yes/no): ");
    std::transform(confirmation.begin(), confirmation.end(), confirmation.begin(), ::tolower);
    
    if (confirmation == "yes" || confirmation == "y") {
        if (phoneBook.removeContact(email)) {
            std::cout << "Contact deleted successfully!" << std::endl;
            storage->save(phoneBook.getAllContacts());
        } else {
            std::cout << "Error deleting contact." << std::endl;
        }
    } else {
        std::cout << "Deletion cancelled." << std::endl;
    }
    
    waitForEnter();
}

void ConsoleUI::editContact() {
    clearScreen();
    std::cout << "=== EDIT CONTACT ===" << std::endl;
    
    // Все контакты с номерами
    const auto& contacts = phoneBook.getAllContacts();
    if (contacts.empty()) {
        std::cout << "Phone book is empty. Nothing to edit." << std::endl;
        waitForEnter();
        return;
    }
    
    std::cout << "All contacts:" << std::endl;
    printContactsWithNumbers(contacts);
    
    // Номер контакта для редактирования
    int contactNumber = StringUtils::readInt("Enter contact number to edit (0 to cancel): ");
    
    if (contactNumber == 0) {
        std::cout << "Edit cancelled." << std::endl;
        waitForEnter();
        return;
    }
    
    // Валидность номера
    if (contactNumber < 1 || contactNumber > static_cast<int>(contacts.size())) {
        std::cout << "Invalid contact number!" << std::endl;
        waitForEnter();
        return;
    }
    
    // Выбранный контакт
    const Contact& contactToEdit = contacts[contactNumber - 1];
    std::string email = contactToEdit.getEmail();
    
    // Текущие данные
    std::cout << "Current contact data:" << std::endl;
    printContact(contactToEdit);
    std::cout << std::endl;
    
    // Новые данные
    std::cout << "Enter new data (leave empty to keep current value):" << std::endl;
    Contact newData = inputContactWithDefaults(contactToEdit);
    
    if (phoneBook.editContact(email, newData)) {
        std::cout << "Contact updated successfully!" << std::endl;
        storage->save(phoneBook.getAllContacts());
    } else {
        std::cout << "Error updating contact." << std::endl;
    }
    
    waitForEnter();
}

void ConsoleUI::searchContacts() {
    clearScreen();
    std::cout << "=== SEARCH CONTACTS ===" << std::endl;
    
    // Поиск по всем полям
    std::string query = StringUtils::readLine("Enter search query: ");
    auto results = phoneBook.search(query);
    
    if (results.empty()) {
        std::cout << "No contacts found." << std::endl;
    } else {
        std::cout << "Found contacts: " << results.size() << std::endl;
        printContacts(results);
    }
    
    waitForEnter();
}

void ConsoleUI::showAllContacts() {
    clearScreen();
    std::cout << "=== ALL CONTACTS ===" << std::endl;
    
    // Все контакты
    const auto& contacts = phoneBook.getAllContacts();
    if (contacts.empty()) {
        std::cout << "Phone book is empty." << std::endl;
    } else {
        std::cout << "Total contacts: " << contacts.size() << std::endl;
        printContacts(contacts);
    }
    
    waitForEnter();
}

void ConsoleUI::printContact(const Contact& contact) const {
    // Информация об одном контакте
    std::cout << "First Name: " << contact.getFirstName() << std::endl;
    std::cout << "Last Name: " << contact.getLastName() << std::endl;
    if (!contact.getMiddleName().empty()) {
        std::cout << "Middle Name: " << contact.getMiddleName() << std::endl;
    }
    if (!contact.getAddress().empty()) {
        std::cout << "Address: " << contact.getAddress() << std::endl;
    }
    if (!contact.getBirthDate().empty()) {
        std::cout << "Birth Date: " << contact.getBirthDate() << std::endl;
    }
    std::cout << "Email: " << contact.getEmail() << std::endl;
    
    // Все номера телефонов
    auto phones = contact.getPhoneNumbers();
    if (!phones.empty()) {
        std::cout << "Phones: ";
        for (size_t i = 0; i < phones.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << StringUtils::formatPhone(phones[i]);
        }
        std::cout << std::endl;
    }
}

void ConsoleUI::printContacts(const std::vector<Contact>& contacts) const {
    // Список контактов
    for (size_t i = 0; i < contacts.size(); ++i) {
        std::cout << "--- Contact #" << (i + 1) << " ---" << std::endl;
        printContact(contacts[i]);
        std::cout << std::endl;
    }
}

Contact ConsoleUI::inputContact(bool forEdit) {
    Contact contact;
    
    std::cout << "Enter contact data:" << std::endl;
    
    // Обязательные поля с валидацией
    std::string input;
    while (true) {
        input = StringUtils::readLine("First Name*: ");
        if (Validator::validateName(input)) {
            contact.setFirstName(input);
            break;
        }
        std::cout << "Invalid first name! Must start with letter, can contain letters, digits, spaces, hyphens." << std::endl;
    }
    
    while (true) {
        input = StringUtils::readLine("Last Name*: ");
        if (Validator::validateName(input)) {
            contact.setLastName(input);
            break;
        }
        std::cout << "Invalid last name! Must start with letter, can contain letters, digits, spaces, hyphens." << std::endl;
    }
    
    if (!forEdit) {
        while (true) {
            input = StringUtils::readLine("Email*: ");
            if (Validator::validateEmail(input)) {
                contact.setEmail(Validator::normalizeEmail(input));
                break;
            }
            std::cout << "Invalid email format!" << std::endl;
        }
    }
    
    // Необязательные поля
    while (true) {
        input = StringUtils::readLine("Middle Name: ");
        if (input.empty() || Validator::validateName(input)) {
            contact.setMiddleName(input);
            break;
        }
        std::cout << "Invalid middle name! Must start with letter, can contain letters, digits, spaces, hyphens." << std::endl;
    }
    
    contact.setAddress(StringUtils::readLine("Address: "));
    
    while (true) {
        input = StringUtils::readLine("Birth Date (YYYY-MM-DD): ");
        if (input.empty() || Validator::validateDate(input)) {
            contact.setBirthDate(input);
            break;
        }
        std::cout << "Invalid date! Use format YYYY-MM-DD and ensure date is valid." << std::endl;
    }
    
    // Телефонные номера
    std::cout << "Phone numbers* (at least one required):" << std::endl;
    std::string phones = inputPhoneNumbers();
    auto phoneList = StringUtils::split(phones, ',');
    contact.setPhoneNumbers(phoneList);
    
    return contact;
}

std::string ConsoleUI::inputPhoneNumbers() {
    std::vector<std::string> phones;
    
    std::cout << "Enter phone numbers (one per line, empty line to finish):" << std::endl;
    
    // Первый номер обязателен
    while (phones.empty()) {
        std::string phone = StringUtils::readLine("Phone*: ");
        if (phone.empty()) {
            std::cout << "At least one phone number is required!" << std::endl;
            continue;
        }
        
        if (Validator::validatePhone(phone)) {
            phones.push_back(Validator::normalizePhone(phone));
            std::cout << "Number added." << std::endl;
        } else {
            std::cout << "Invalid phone format! Try again." << std::endl;
        }
    }
    
    // Остальные номера опциональны
    while (true) {
        std::string phone = StringUtils::readLine("Phone (optional, empty to finish): ");
        if (phone.empty()) {
            break;
        }
        
        if (Validator::validatePhone(phone)) {
            phones.push_back(Validator::normalizePhone(phone));
            std::cout << "Number added." << std::endl;
        } else {
            std::cout << "Invalid phone format! Try again." << std::endl;
        }
    }
    
    return StringUtils::join(phones, ",");
}

void ConsoleUI::clearScreen() {
    // Очистка экрана для разных операционных систем
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

void ConsoleUI::waitForEnter() {
    // Ожидание нажатия Enter
    std::cout << "Press Enter to continue...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

void ConsoleUI::showSearchMenu() {
    clearScreen();
    std::cout << "=== SEARCH CONTACTS ===" << std::endl;
    std::cout << "1. Search by first name" << std::endl;
    std::cout << "2. Search by last name" << std::endl;
    std::cout << "3. Search by email" << std::endl;
    std::cout << "4. Search by phone" << std::endl;
    std::cout << "5. Search all fields" << std::endl;
    std::cout << "0. Back" << std::endl;
    std::cout << "=======================" << std::endl;
}

void ConsoleUI::handleSearch() {
    // Меню поиска
    showSearchMenu();
    int choice = StringUtils::readInt("Choose search type: ");
    
    if (choice == 0) return;
    
    // Поле для поиска
    std::string field;
    switch (choice) {
        case 1: field = "firstname"; break;
        case 2: field = "lastname"; break;
        case 3: field = "email"; break;
        case 4: field = "phone"; break;
        case 5: field = "all"; break;
        default: 
            std::cout << "Invalid choice!" << std::endl;
            waitForEnter();
            return;
    }
    
    // Выполнение поиска
    std::string query = StringUtils::readLine("Enter search query: ");
    auto results = phoneBook.searchByField(field, query);
    
    // Результаты
    if (results.empty()) {
        std::cout << "No contacts found." << std::endl;
    } else {
        std::cout << "Found contacts: " << results.size() << std::endl;
        printContacts(results);
    }
    
    waitForEnter();
}

void ConsoleUI::printContactsWithNumbers(const std::vector<Contact>& contacts) const {
    for (size_t i = 0; i < contacts.size(); ++i) {
        std::cout << "[" << (i + 1) << "] ";
        std::cout << contacts[i].getFirstName() << " " 
                  << contacts[i].getLastName() << " (" 
                  << contacts[i].getEmail() << ")" << std::endl;
    }
    std::cout << std::endl;
}

Contact ConsoleUI::inputContactWithDefaults(const Contact& defaultContact) {
    Contact contact;
    
    // Текущий email (нельзя менять при редактировании)
    contact.setEmail(defaultContact.getEmail());
    
    // Запрос новых значений с подсказками текущих
    std::string input;
    
    // Имя с валидацией
    while (true) {
        std::cout << "First Name [" << defaultContact.getFirstName() << "]: ";
        input = StringUtils::readLine("");
        if (input.empty()) {
            contact.setFirstName(defaultContact.getFirstName());
            break;
        }
        if (Validator::validateName(input)) {
            contact.setFirstName(input);
            break;
        }
        std::cout << "Invalid first name! Try again." << std::endl;
    }
    
    // Фамилия с валидацией
    while (true) {
        std::cout << "Last Name [" << defaultContact.getLastName() << "]: ";
        input = StringUtils::readLine("");
        if (input.empty()) {
            contact.setLastName(defaultContact.getLastName());
            break;
        }
        if (Validator::validateName(input)) {
            contact.setLastName(input);
            break;
        }
        std::cout << "Invalid last name! Try again." << std::endl;
    }
    
    // Отчество с валидацией
    while (true) {
        std::cout << "Middle Name [" << defaultContact.getMiddleName() << "]: ";
        input = StringUtils::readLine("");
        if (input.empty()) {
            contact.setMiddleName(defaultContact.getMiddleName());
            break;
        }
        if (Validator::validateName(input)) {
            contact.setMiddleName(input);
            break;
        }
        std::cout << "Invalid middle name! Try again." << std::endl;
    }
    
    // Адрес
    std::cout << "Address [" << defaultContact.getAddress() << "]: ";
    input = StringUtils::readLine("");
    contact.setAddress(input.empty() ? defaultContact.getAddress() : input);
    
    // Дата рождения с валидацией
    while (true) {
        std::cout << "Birth Date [" << defaultContact.getBirthDate() << "]: ";
        input = StringUtils::readLine("");
        if (input.empty()) {
            contact.setBirthDate(defaultContact.getBirthDate());
            break;
        }
        if (Validator::validateDate(input)) {
            contact.setBirthDate(input);
            break;
        }
        std::cout << "Invalid date! Use format YYYY-MM-DD." << std::endl;
    }
    
    // Телефонные номера
    std::cout << "\nPhone numbers (current: ";
    auto currentPhones = defaultContact.getPhoneNumbers();
    for (size_t i = 0; i < currentPhones.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << currentPhones[i];
    }
    std::cout << ")" << std::endl;
    
    std::cout << "Enter new phone numbers (leave empty to keep current):" << std::endl;
    std::string phones = inputPhoneNumbers();
    if (!phones.empty()) {
        auto phoneList = StringUtils::split(phones, ',');
        contact.setPhoneNumbers(phoneList);
    } else {
        // Если не ввели новые номера, оставляются старые
        contact.setPhoneNumbers(currentPhones);
    }
    
    return contact;
}