#include "storage/DatabaseStorage.h"
#include "core/Contact.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include <QUuid>
#include <QDate>

DatabaseStorage::DatabaseStorage(const std::string& host, int port, 
                                 const std::string& dbName,
                                 const std::string& user, 
                                 const std::string& password)
    : isConnected(false)
{
    connectionName = generateConnectionName();
    db = QSqlDatabase::addDatabase("QPSQL", connectionName);
    
    db.setHostName(QString::fromStdString(host));
    db.setPort(port);
    db.setDatabaseName(QString::fromStdString(dbName));
    db.setUserName(QString::fromStdString(user));
    db.setPassword(QString::fromStdString(password));

    if (connect()) {
        createTable();
    }
}

DatabaseStorage::~DatabaseStorage() {
    disconnect();
    QSqlDatabase::removeDatabase(connectionName);
}

QString DatabaseStorage::generateConnectionName() {
    return "phonebook_" + QUuid::createUuid().toString();
}

bool DatabaseStorage::connect() {
    if (isConnected) {
        return true;
    }

    // Детальная диагностика
    qDebug() << "=== Database Connection Attempt ===";
    qDebug() << "Host:" << db.hostName();
    qDebug() << "Port:" << db.port();
    qDebug() << "Database:" << db.databaseName();
    qDebug() << "Username:" << db.userName();
    qDebug() << "Driver:" << db.driverName();
    
    if (db.open()) {
        isConnected = true;
        qDebug() << "✓ Successfully connected to PostgreSQL database";
        return true;
    } else {
        qDebug() << "✗ Database connection error:" << db.lastError().text();
        qDebug() << "Error type:" << db.lastError().type();
        qDebug() << "Error number:" << db.lastError().nativeErrorCode();
        isConnected = false;
        return false;
    }
}

void DatabaseStorage::disconnect() {
    if (isConnected && db.isOpen()) {
        db.close();
        isConnected = false;
        qDebug() << "Disconnected from database";
    }
}

bool DatabaseStorage::isConnectionOpen() const {
    return isConnected && db.isOpen();
}

bool DatabaseStorage::createTable() {
    if (!isConnectionOpen()) {
        qDebug() << "Cannot create table: database not connected";
        return false;
    }

    QString createTableQuery = R"(
        CREATE TABLE IF NOT EXISTS contacts (
            id SERIAL PRIMARY KEY,
            first_name VARCHAR(255) NOT NULL,
            last_name VARCHAR(255) NOT NULL,
            middle_name VARCHAR(255),
            address TEXT,
            birth_date DATE,
            email VARCHAR(255) UNIQUE NOT NULL,
            phone_numbers TEXT NOT NULL
        )
    )";

    QSqlQuery query(db);
    if (query.exec(createTableQuery)) {
        qDebug() << "Table 'contacts' created or already exists";
        return true;
    } else {
        qDebug() << "Error creating table:" << query.lastError().text();
        return false;
    }
}

bool DatabaseStorage::clearTable() {
    if (!isConnectionOpen()) {
        return false;
    }

    QSqlQuery query(db);
    if (query.exec("DELETE FROM contacts")) {
        qDebug() << "Table cleared";
        return true;
    } else {
        qDebug() << "Error clearing table:" << query.lastError().text();
        return false;
    }
}

bool DatabaseStorage::save(const std::vector<Contact>& contacts) {
    if (!isConnectionOpen()) {
        qDebug() << "Cannot save: database not connected";
        return false;
    }

    // Начинаем транзакцию
    db.transaction();

    // Очищаем таблицу
    if (!clearTable()) {
        db.rollback();
        return false;
    }

    // Вставляем все контакты
    for (const auto& contact : contacts) {
        if (!addContact(contact)) {
            db.rollback();
            return false;
        }
    }

    // Фиксируем транзакцию
    if (db.commit()) {
        qDebug() << "Saved" << contacts.size() << "contacts to database";
        return true;
    } else {
        qDebug() << "Error committing transaction:" << db.lastError().text();
        db.rollback();
        return false;
    }
}

std::vector<Contact> DatabaseStorage::load() {
    std::vector<Contact> contacts;

    if (!isConnectionOpen()) {
        qDebug() << "Cannot load: database not connected";
        return contacts;
    }

    QSqlQuery query(db);
    if (!query.exec("SELECT first_name, last_name, middle_name, address, birth_date, email, phone_numbers FROM contacts")) {
        qDebug() << "Error loading contacts:" << query.lastError().text();
        return contacts;
    }

    while (query.next()) {
        Contact contact;
        
        contact.setFirstName(query.value(0).toString().toStdString());
        contact.setLastName(query.value(1).toString().toStdString());
        contact.setMiddleName(query.value(2).toString().toStdString());
        contact.setAddress(query.value(3).toString().toStdString());
        
        // Дата может быть NULL
        if (!query.value(4).isNull()) {
            contact.setBirthDate(query.value(4).toDate().toString("yyyy-MM-dd").toStdString());
        }
        
        contact.setEmail(query.value(5).toString().toStdString());
        
        // Парсим телефоны (они хранятся как строка через запятую)
        QString phonesStr = query.value(6).toString();
        QStringList phonesList = phonesStr.split(",", QString::SkipEmptyParts);
        std::vector<std::string> phones;
        for (const QString& phone : phonesList) {
            phones.push_back(phone.trimmed().toStdString());
        }
        contact.setPhoneNumbers(phones);

        contacts.push_back(contact);
    }

    qDebug() << "Loaded" << contacts.size() << "contacts from database";
    return contacts;
}

bool DatabaseStorage::addContact(const Contact& contact) {
    if (!isConnectionOpen()) {
        return false;
    }

    // Формируем строку с телефонами
    QString phonesStr;
    auto phones = contact.getPhoneNumbers();
    for (size_t i = 0; i < phones.size(); ++i) {
        if (i > 0) phonesStr += ",";
        phonesStr += QString::fromStdString(phones[i]);
    }

    QSqlQuery query(db);
    query.prepare(R"(
        INSERT INTO contacts (first_name, last_name, middle_name, address, birth_date, email, phone_numbers)
        VALUES (:first_name, :last_name, :middle_name, :address, :birth_date, :email, :phone_numbers)
    )");

    query.bindValue(":first_name", QString::fromStdString(contact.getFirstName()));
    query.bindValue(":last_name", QString::fromStdString(contact.getLastName()));
    query.bindValue(":middle_name", QString::fromStdString(contact.getMiddleName()));
    query.bindValue(":address", QString::fromStdString(contact.getAddress()));
    
    // Дата может быть пустой
    if (contact.getBirthDate().empty()) {
        query.bindValue(":birth_date", QVariant(QVariant::Date));
    } else {
        query.bindValue(":birth_date", QString::fromStdString(contact.getBirthDate()));
    }
    
    query.bindValue(":email", QString::fromStdString(contact.getEmail()));
    query.bindValue(":phone_numbers", phonesStr);

    if (query.exec()) {
        return true;
    } else {
        qDebug() << "Error adding contact:" << query.lastError().text();
        return false;
    }
}

bool DatabaseStorage::removeContact(const std::string& email) {
    if (!isConnectionOpen()) {
        return false;
    }

    QSqlQuery query(db);
    query.prepare("DELETE FROM contacts WHERE email = :email");
    query.bindValue(":email", QString::fromStdString(email));

    if (query.exec()) {
        return query.numRowsAffected() > 0;
    } else {
        qDebug() << "Error removing contact:" << query.lastError().text();
        return false;
    }
}

bool DatabaseStorage::updateContact(const std::string& email, const Contact& newData) {
    if (!isConnectionOpen()) {
        return false;
    }

    // Формируем строку с телефонами
    QString phonesStr;
    auto phones = newData.getPhoneNumbers();
    for (size_t i = 0; i < phones.size(); ++i) {
        if (i > 0) phonesStr += ",";
        phonesStr += QString::fromStdString(phones[i]);
    }

    QSqlQuery query(db);
    query.prepare(R"(
        UPDATE contacts 
        SET first_name = :first_name,
            last_name = :last_name,
            middle_name = :middle_name,
            address = :address,
            birth_date = :birth_date,
            email = :new_email,
            phone_numbers = :phone_numbers
        WHERE email = :old_email
    )");

    query.bindValue(":first_name", QString::fromStdString(newData.getFirstName()));
    query.bindValue(":last_name", QString::fromStdString(newData.getLastName()));
    query.bindValue(":middle_name", QString::fromStdString(newData.getMiddleName()));
    query.bindValue(":address", QString::fromStdString(newData.getAddress()));
    
    if (newData.getBirthDate().empty()) {
        query.bindValue(":birth_date", QVariant(QVariant::Date));
    } else {
        query.bindValue(":birth_date", QString::fromStdString(newData.getBirthDate()));
    }
    
    query.bindValue(":new_email", QString::fromStdString(newData.getEmail()));
    query.bindValue(":phone_numbers", phonesStr);
    query.bindValue(":old_email", QString::fromStdString(email));

    if (query.exec()) {
        return query.numRowsAffected() > 0;
    } else {
        qDebug() << "Error updating contact:" << query.lastError().text();
        return false;
    }
}

bool DatabaseStorage::backupExists() const {

    return false;
}

bool DatabaseStorage::createBackup() {
    if (!isConnectionOpen()) {
        return false;
    }

    // Создаем таблицу backup если не существует
    QSqlQuery query(db);
    if (!query.exec("DROP TABLE IF EXISTS contacts_backup")) {
        qDebug() << "Error dropping backup table:" << query.lastError().text();
        return false;
    }

    if (!query.exec("CREATE TABLE contacts_backup AS SELECT * FROM contacts")) {
        qDebug() << "Error creating backup:" << query.lastError().text();
        return false;
    }

    qDebug() << "Backup created successfully";
    return true;
}

bool DatabaseStorage::restoreFromBackup() {
    if (!isConnectionOpen()) {
        return false;
    }

    QSqlQuery query(db);
    
    // Проверяем существование backup таблицы
    if (!query.exec("SELECT COUNT(*) FROM contacts_backup")) {
        qDebug() << "Backup table doesn't exist";
        return false;
    }

    // Начинаем транзакцию
    db.transaction();

    // Очищаем основную таблицу
    if (!query.exec("DELETE FROM contacts")) {
        qDebug() << "Error clearing contacts table:" << query.lastError().text();
        db.rollback();
        return false;
    }

    // Копируем данные из backup
    if (!query.exec("INSERT INTO contacts SELECT * FROM contacts_backup")) {
        qDebug() << "Error restoring from backup:" << query.lastError().text();
        db.rollback();
        return false;
    }

    if (db.commit()) {
        qDebug() << "Restored from backup successfully";
        return true;
    } else {
        db.rollback();
        return false;
    }
}

bool DatabaseStorage::executeQuery(const QString& query) {
    QSqlQuery q(db);
    if (q.exec(query)) {
        return true;
    } else {
        qDebug() << "Query error:" << q.lastError().text();
        return false;
    }
}