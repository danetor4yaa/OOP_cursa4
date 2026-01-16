#include "storage/FileStorage.h"
#include "core/Contact.h"
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QDebug>
#include <QMessageBox>

FileStorage::FileStorage(const std::string& filename) 
    : filename(filename) {
    
    // Проверяем существование папки data
    QDir dir;
    QString dataDir = QString::fromStdString(filename).section('/', 0, -2);
    if (!dataDir.isEmpty() && !dir.exists(dataDir)) {
        dir.mkpath(dataDir);
    }
}

bool FileStorage::save(const std::vector<Contact>& contacts) {
    // Создаем backup перед сохранением
    if (QFile::exists(QString::fromStdString(filename))) {
        createBackup();
    }
    
    QFile file(QString::fromStdString(filename));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        qDebug() << "Error: Could not open file for writing:" << file.errorString();
        return false;
    }
    
    QTextStream out(&file);
    out.setCodec("UTF-8");  // Qt 5 использует setCodec вместо setEncoding
    
    for (const auto& contact : contacts) {
        out << QString::fromStdString(contact.toString()) << "\n";
    }
    
    file.close();
    return true;
}

std::vector<Contact> FileStorage::load() {
    std::vector<Contact> contacts;
    
    QFile file(QString::fromStdString(filename));
    if (!file.exists()) {
        qDebug() << "File not found, will create new:" << filename.c_str();
        // Создаем пустой файл
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qDebug() << "Error creating file:" << file.errorString();
        }
        file.close();
        return contacts;
    }
    
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "Error opening file:" << file.errorString();
        return contacts;
    }
    
    QTextStream in(&file);
    in.setCodec("UTF-8");  // Qt 5 использует setCodec
    
    int lineNumber = 0;
    while (!in.atEnd()) {
        lineNumber++;
        QString line = in.readLine().trimmed();
        if (!line.isEmpty()) {
            try {
                Contact contact = Contact::fromString(line.toStdString());
                if (contact.isValid()) {
                    contacts.push_back(contact);
                } else {
                    qDebug() << "Invalid contact data at line" << lineNumber << ":" << line;
                }
            } catch (const std::exception& e) {
                qDebug() << "Error parsing contact at line" << lineNumber << ":" << e.what();
            }
        }
    }
    
    file.close();
    qDebug() << "Loaded" << contacts.size() << "contacts from" << filename.c_str();
    return contacts;
}

bool FileStorage::backupExists() const {
    QString backupFile = QString::fromStdString(filename) + ".backup";
    QFile file(backupFile);
    return file.exists();
}

bool FileStorage::createBackup() {
    QFile source(QString::fromStdString(filename));
    if (!source.exists()) {
        qDebug() << "No file to backup:" << filename.c_str();
        return true; // Нет файла для backup
    }
    
    QString backupFile = QString::fromStdString(filename) + ".backup";
    QFile dest(backupFile);
    
    // Удаляем старый backup если существует
    if (dest.exists()) {
        if (!dest.remove()) {
            qDebug() << "Failed to remove old backup:" << dest.errorString();
            return false;
        }
    }
    
    // Копируем файл
    if (!source.copy(backupFile)) {
        qDebug() << "Failed to create backup:" << source.errorString();
        return false;
    }
    
    qDebug() << "Backup created:" << backupFile;
    return true;
}

bool FileStorage::restoreFromBackup() {
    QString backupFile = QString::fromStdString(filename) + ".backup";
    QFile source(backupFile);
    if (!source.exists()) {
        qDebug() << "Backup file not found:" << backupFile;
        return false;
    }
    
    QFile dest(QString::fromStdString(filename));
    if (dest.exists()) {
        if (!dest.remove()) {
            qDebug() << "Failed to remove existing file:" << dest.errorString();
            return false;
        }
    }
    
    if (!source.copy(QString::fromStdString(filename))) {
        qDebug() << "Failed to restore from backup:" << source.errorString();
        return false;
    }
    
    qDebug() << "Restored from backup:" << backupFile;
    return true;
}