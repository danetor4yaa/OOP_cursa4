#ifndef FILESTORAGE_H
#define FILESTORAGE_H

#include "IStorage.h"
#include <string>
#include <vector>

class Contact;

class FileStorage : public IStorage {
private:
    std::string filename;

public:
    FileStorage(const std::string& filename);

    // Реализация интерфейса IStorage
    bool save(const std::vector<Contact>& contacts) override;
    std::vector<Contact> load() override;
    bool backupExists() const override;
    bool createBackup() override;
    bool restoreFromBackup() override;

    // Дополнительные методы
    std::string getFilename() const { return filename; }
    void setFilename(const std::string& newFilename) { filename = newFilename; }
};

#endif