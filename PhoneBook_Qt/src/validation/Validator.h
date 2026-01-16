#ifndef VALIDATOR_H
#define VALIDATOR_H

#include <string>

class Contact;

class Validator {
public:
    // Основные методы валидации
    static bool validateName(const std::string& name);
    static bool validatePhone(const std::string& phone);
    static bool validateEmail(const std::string& email);
    static bool validateDate(const std::string& date);

    // Нормализация данных
    static std::string normalizeName(const std::string& name);
    static std::string normalizePhone(const std::string& phone);
    static std::string normalizeEmail(const std::string& email);
    static std::string normalizeDate(const std::string& date);

    // Валидация контакта целиком
    static bool validateContact(const Contact& contact);

    // Методы для получения сообщений об ошибках
    static std::string getEmailValidationMessage(const std::string& email);
    static std::string getDateValidationMessage(const std::string& date);

private:
    // Вспомогательные методы
    static bool isLeapYear(int year);
    static int getDaysInMonth(int month, int year);
    static std::string removeExtraSpaces(const std::string& str);
};

#endif