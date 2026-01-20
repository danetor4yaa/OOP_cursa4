#ifndef DATABASESTORAGE_H
#define DATABASESTORAGE_H

#include "IStorage.h"
#include <QSqlDatabase>
#include <QString>
#include <string>
#include <vector>

class Contact;

class DatabaseStorage : public IStorage {
private:
    QSqlDatabase db;
    QString connectionName;
    bool isConnected;

public:
    DatabaseStorage(const std::string& host = "localhost", 
                   int port = 5432,
                   const std::string& dbName = "phonebook",
                   const std::string& user = "postgres",
                   const std::string& password = "");
    ~DatabaseStorage();

    // Реализация интерфейса IStorage
    bool save(const std::vector<Contact>& contacts) override;
    std::vector<Contact> load() override;
    bool backupExists() const override;
    bool createBackup() override;
    bool restoreFromBackup() override;

    // Специфичные методы для БД
    bool connect();
    void disconnect();
    bool isConnectionOpen() const;
    bool createTable();
    bool clearTable();
    
    // Операции с отдельными контактами
    bool addContact(const Contact& contact);
    bool removeContact(const std::string& email);
    bool updateContact(const std::string& email, const Contact& newData);

private:
    bool executeQuery(const QString& query);
    QString generateConnectionName();
};

#endif