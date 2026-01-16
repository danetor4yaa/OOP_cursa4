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
    
    // Проверяем допустимые символы
    QRegularExpression regex("^[A-Za-zА-Яа-яЁё0-9\\s\\-]+$");
    QRegularExpressionMatch match = regex.match(qName);
    return match.hasMatch();
}

bool Validator::validatePhone(const std::string& phone) {
    QString qPhone = QString::fromStdString(phone);
    
    // Удаляем все пробелы и дефисы для проверки
    QString normalized = qPhone;
    normalized.remove(' ');
    normalized.remove('-');
    normalized.remove('(');
    normalized.remove(')');
    
    QRegularExpression regex(
        "^(\\+7|8)[\\s\\-\\(]?\\d{3}[\\s\\-\\)]?\\d{3}[\\s\\-]?\\d{2}[\\s\\-]?\\d{2}$"
    );
    
    QRegularExpressionMatch match = regex.match(qPhone);
    if (!match.hasMatch()) {
        return false;
    }
    
    QString digitsOnly;
    for (QChar ch : qPhone) {
        if (ch.isDigit() || (digitsOnly.isEmpty() && ch == '+')) {
            digitsOnly.append(ch);
        }
    }
    
    if (digitsOnly.startsWith("+7")) {
        return digitsOnly.length() == 12;
    } else if (digitsOnly.startsWith("8")) {
        return digitsOnly.length() == 11;
    }
    
    return false;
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
    for (char c : phone) {
        if (std::isdigit(c) || (!result.empty() && result[0] == '+' && c == '+')) {
            result += c;
        }
    }
    return result;
}

std::string Validator::normalizeEmail(const std::string& email) {
    std::string normalized = email;
    
    // Удаляем все пробелы
    normalized.erase(std::remove(normalized.begin(), normalized.end(), ' '), normalized.end());
    
    // Приводим к нижнему регистру для единообразия
    std::transform(normalized.begin(), normalized.end(), normalized.begin(), ::tolower);
    
    return normalized;
}

std::string Validator::normalizeDate(const std::string& date) {
    return removeExtraSpaces(date);
}

bool Validator::validateContact(const Contact& contact) {
    return validateName(contact.getFirstName()) &&
           validateName(contact.getLastName()) &&
           (contact.getMiddleName().empty() || validateName(contact.getMiddleName())) &&
           validateEmail(contact.getEmail()) &&
           (contact.getBirthDate().empty() || validateDate(contact.getBirthDate())) &&
           !contact.getPhoneNumbers().empty() &&
           validatePhone(contact.getPhoneNumbers()[0]);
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
    if (username.empty()) {
        return "Username part cannot be empty";
    }
    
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
    
    // Проверяем наличие точки в домене
    if (domain.find('.') == std::string::npos) {
        return "Domain must contain at least one dot (.)";
    }
    
    // Проверяем что домен не начинается и не заканчивается точкой или дефисом
    if (domain[0] == '.' || domain[0] == '-' || 
        domain[domain.length() - 1] == '.' || domain[domain.length() - 1] == '-') {
        return "Domain cannot start or end with dot or hyphen";
    }
    
    // Проверяем допустимые символы в домене
    for (char c : domain) {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || 
              (c >= '0' && c <= '9') || c == '.' || c == '-')) {
            return "Domain can contain only Latin letters, digits, dots and hyphens";
        }
    }
    
    // Проверяем последнюю часть домена (TLD)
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
    
    return ""; // Нет ошибок
}