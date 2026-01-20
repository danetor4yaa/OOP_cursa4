#include "validation/Validator.h"
#include <regex>
#include <sstream>
#include <algorithm>
#include <QRegularExpression>
#include <QDate>
#include <QDebug>
#include "core/Contact.h"

bool Validator::validateName(const std::string& name) {
    if (name.empty()) return true;

    QString qName = QString::fromStdString(name);

    // Проверяем, что строка не начинается и не заканчивается дефисом или пробелом
    if (qName.startsWith('-') || qName.startsWith(' ') || 
        qName.endsWith('-') || qName.endsWith(' ')) {
        return false;
    }

    // Проверяем допустимые символы т.е буквы любых алфавитов, цифры, пробелы, дефисы
    QRegularExpression regex("^[\\p{L}0-9\\s\\-]+$");
    QRegularExpressionMatch match = regex.match(qName);
    return match.hasMatch();
}

bool Validator::validatePhone(const std::string& phone) {
    if (phone.empty()) return false;

    QString qPhone = QString::fromStdString(phone);

    // Поддерживаемые форматы:
    // +78121234567, 88121234567
    // +7(812)1234567, 8(812)1234567
    // +7(812)123-45-67, 8(812)123-45-67
    
    QRegularExpression regex(
        "^(\\+7|8)"                          // начало: +7 или 8
        "[\\s\\-]?"                          // опциональный пробел/дефис
        "\\(?"                               //опциональная открывающая скобка
        "(\\d{3})"                           // код города (3 цифры)
        "\\)?"                               // опциональная закрывающая скобка
        "[\\s\\-]?"                          // опциональный пробел/дефис
        "(\\d{3})"                           // первые 3 цифры номера
        "[\\s\\-]?"                          // опциональный пробел/дефис
        "(\\d{2})"                           // следующие 2 цифры
        "[\\s\\-]?"                          // опциональный пробел/дефис
        "(\\d{2})$"                          // последние 2 цифры
    );

    return regex.match(qPhone).hasMatch();
}

bool Validator::validateEmail(const std::string& email) {
    std::string normalized = normalizeEmail(email);

    if (normalized.empty()) {
        return false;
    }

    size_t at_pos = normalized.find('@');
    if (at_pos == std::string::npos || at_pos == 0) {
        return false;
    }

    // Проверяем имя пользователя (до @)
    std::string username = normalized.substr(0, at_pos);
    if (username.empty()) {
        return false;
    }

    // Имя пользователя должно состоять только из латинских букв и цифр
    for (char c : username) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) {
            return false;
        }
    }

    // Проверяем домен (после @)
    std::string domain = normalized.substr(at_pos + 1);
    if (domain.empty()) {
        return false;
    }

    // Домен должен содержать хотя бы одну точку
    if (domain.find('.') == std::string::npos) {
        return false;
    }

    // Домен должен состоять из латинских букв, цифр, точек и дефисов
    // И не должен начинаться или заканчиваться точкой или дефисом
    if (domain[0] == '.' || domain[0] == '-' || 
        domain[domain.length() - 1] == '.' || domain[domain.length() - 1] == '-') {
        return false;
    }

    for (char c : domain) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || 
              (c >= '0' && c <= '9') || c == '.' || c == '-')) {
            return false;
        }
    }

    // Должна быть хотя бы одна буква в последней части домена
    std::string lastPart = domain.substr(domain.find_last_of('.') + 1);
    if (lastPart.empty()) {
        return false;
    }

    bool hasLetter = false;
    for (char c : lastPart) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
            hasLetter = true;
            break;
        }
    }

    return hasLetter;
}

bool Validator::validateDate(const std::string& date) {
    if (date.empty()) return true;

    QRegularExpression formatRegex("^\\d{4}-\\d{2}-\\d{2}$");
    if (!formatRegex.match(QString::fromStdString(date)).hasMatch()) {
        return false;
    }

    QDate qdate = QDate::fromString(QString::fromStdString(date), "yyyy-MM-dd");

    if (!qdate.isValid()) {
        return false;
    }

    // Проверяем что дата не в будущем
    if (qdate > QDate::currentDate()) {
        return false;
    }

    // Проверяем год (разумные пределы)
    if (qdate.year() < 1900 || qdate.year() > QDate::currentDate().year()) {
        return false;
    }

    return true;
}

// Нормализация данных
std::string Validator::normalizeName(const std::string& name) {
    return removeExtraSpaces(name);
}

std::string Validator::normalizePhone(const std::string& phone) {
    std::string result;
    bool hasPlus = false;
    
    for (char c : phone) {
        if (std::isdigit(c)) {
            result += c;
        } else if (c == '+' && !hasPlus) {
            result += c;
            hasPlus = true;
        }
    }
    
    // Нормализуем 8 в +7
    if (!result.empty() && result[0] == '8') {
        result = "+7" + result.substr(1);
    }
    
    return result;
}

std::string Validator::normalizeEmail(const std::string& email) {
    std::string result;
    
    // Удаляем все пробелы
    for (char c : email) {
        if (!std::isspace(c)) {
            result += c;
        }
    }
    
    return result;
}

std::string Validator::normalizeDate(const std::string& date) {
    std::string cleaned = removeExtraSpaces(date);
    
    // Если формат YYYYMMDD, преобразуем в YYYY-MM-DD
    if (cleaned.length() == 8 && cleaned.find('-') == std::string::npos) {
        return cleaned.substr(0, 4) + "-" + cleaned.substr(4, 2) + "-" + cleaned.substr(6, 2);
    }
    
    return cleaned;
}

bool Validator::validateContact(const Contact& contact) {
    // Обязательные поля: Имя, Фамилия, email, 1 номер
    if (contact.getFirstName().empty()) return false;
    if (contact.getLastName().empty()) return false;
    if (contact.getEmail().empty()) return false;
    if (contact.getPhoneNumbers().empty()) return false;

    // Валидация каждого поля
    if (!validateName(contact.getFirstName())) return false;
    if (!validateName(contact.getLastName())) return false;
    if (!validateName(contact.getMiddleName())) return false;
    if (!validateEmail(contact.getEmail())) return false;
    if (!validateDate(contact.getBirthDate())) return false;

    // Проверяем что хотя бы один номер валиден
    bool hasValidPhone = false;
    for (const auto& phone : contact.getPhoneNumbers()) {
        if (validatePhone(phone)) {
            hasValidPhone = true;
            break;
        }
    }

    return hasValidPhone;
}

// Вспомогательные методы
bool Validator::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int Validator::getDaysInMonth(int month, int year) {
    switch (month) {
        case 2: return isLeapYear(year) ? 29 : 28;
        case 4: case 6: case 9: case 11: return 30;
        default: return 31;
    }
}

std::string Validator::removeExtraSpaces(const std::string& str) {
    std::string result;
    bool lastWasSpace = true;

    for (char c : str) {
        if (std::isspace(c)) {
            if (!lastWasSpace) {
                result += ' ';
                lastWasSpace = true;
            }
        } else {
            result += c;
            lastWasSpace = false;
        }
    }

    // Удаляем конечный пробел
    if (!result.empty() && std::isspace(result.back())) {
        result.pop_back();
    }

    return result;
}

std::string Validator::getEmailValidationMessage(const std::string& email) {
    std::string normalized = normalizeEmail(email);

    if (normalized.empty()) {
        return "Email cannot be empty";
    }

    size_t at_pos = normalized.find('@');
    if (at_pos == std::string::npos) {
        return "Email must contain @ symbol";
    }

    if (at_pos == 0) {
        return "Username part cannot be empty";
    }

    // Проверяем имя пользователя
    std::string username = normalized.substr(0, at_pos);
    for (char c : username) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) {
            return "Username must contain only Latin letters and digits";
        }
    }

    // Проверяем домен
    std::string domain = normalized.substr(at_pos + 1);
    if (domain.empty()) {
        return "Domain part cannot be empty";
    }

    if (domain.find('.') == std::string::npos) {
        return "Domain must contain at least one dot (.)";
    }

    if (domain[0] == '.' || domain[0] == '-' || 
        domain[domain.length() - 1] == '.' || domain[domain.length() - 1] == '-') {
        return "Domain cannot start or end with dot or hyphen";
    }

    for (char c : domain) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || 
              (c >= '0' && c <= '9') || c == '.' || c == '-')) {
            return "Domain can contain only Latin letters, digits, dots and hyphens";
        }
    }

    std::string lastPart = domain.substr(domain.find_last_of('.') + 1);
    if (lastPart.empty()) {
        return "Domain extension (after last dot) cannot be empty";
    }

    bool hasLetter = false;
    for (char c : lastPart) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
            hasLetter = true;
            break;
        }
    }

    if (!hasLetter) {
        return "Domain extension must contain at least one letter";
    }

    return ""; // Нет ошибок
}

std::string Validator::getDateValidationMessage(const std::string& date) {
    if (date.empty()) return "";

    QRegularExpression formatRegex("^\\d{4}-\\d{2}-\\d{2}$");
    if (!formatRegex.match(QString::fromStdString(date)).hasMatch()) {
        return "Date must be in format YYYY-MM-DD";
    }

    QDate qdate = QDate::fromString(QString::fromStdString(date), "yyyy-MM-dd");

    if (!qdate.isValid()) {
        return "Invalid date";
    }

    if (qdate > QDate::currentDate()) {
        return "Birth date cannot be in the future";
    }

    if (qdate.year() < 1900) {
        return "Year must be 1900 or later";
    }

    return "";
}