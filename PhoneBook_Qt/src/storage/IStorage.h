#ifndef ISTORAGE_H
#define ISTORAGE_H

#include <vector>
#include <string>

class Contact;

// Интерфейс для всех типов хранилищ
class IStorage {
public:
    virtual ~IStorage() = default;

    // Основные операции
    virtual bool save(const std::vector<Contact>& contacts) = 0;
    virtual std::vector<Contact> load() = 0;

    // Утилиты
    virtual bool backupExists() const = 0;
    virtual bool createBackup() = 0;
    virtual bool restoreFromBackup() = 0;
};

#endif