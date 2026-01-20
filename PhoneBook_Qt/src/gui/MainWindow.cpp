#include "gui/MainWindow.h"
#include "ui_mainwindow.h"
#include "gui/ContactDialog.h"
#include "validation/Validator.h"
#include "storage/FileStorage.h"
#include "storage/DatabaseStorage.h"
#include <QMessageBox>
#include <QHeaderView>
#include <QFileInfo>
#include <QShortcut>
#include <QInputDialog>
#include <QLabel>
#include <QComboBox>
#include <QHBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , currentStorageType(StorageType::FILE)
{
    ui->setupUi(this);

    // Настройка интерфейса
    setupTable();
    setupStorageSelector();
    
    // По умолчанию используем файловое хранилище
    storage = std::make_unique<FileStorage>("data/contacts.txt");
    loadContacts();

    // Подключение сигналов
    connect(ui->addButton, &QPushButton::clicked, this, &MainWindow::onAddContact);
    connect(ui->editButton, &QPushButton::clicked, this, &MainWindow::onEditContact);
    connect(ui->deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteContact);
    connect(ui->searchButton, &QPushButton::clicked, this, &MainWindow::onSearch);
    connect(ui->sortComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onSortChanged);
    connect(ui->searchLineEdit, &QLineEdit::textChanged, this, &MainWindow::onSearch);
    connect(ui->contactsTable, &QTableWidget::doubleClicked,
            this, &MainWindow::onTableDoubleClick);

    // Горячие клавиши
    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_N), this, SLOT(onAddContact()));
    new QShortcut(QKeySequence(Qt::Key_Delete), this, SLOT(onDeleteContact()));

    // Меню
    connect(ui->actionExit, &QAction::triggered, this, &QMainWindow::close);
    connect(ui->actionAbout, &QAction::triggered, this, []() {
        QMessageBox::about(nullptr, "About Phone Book", 
            "Phone Book Application\nVersion 2.0\n\nContact management with File and PostgreSQL storage support.");
    });
}

MainWindow::~MainWindow() {
    saveContacts();
    delete ui;
}

void MainWindow::setupStorageSelector() {
    // Создание виджетов для выбора типа хранилища
    QWidget* storageWidget = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(storageWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    
    QLabel* label = new QLabel("Storage Type:", storageWidget);
    QComboBox* storageCombo = new QComboBox(storageWidget);
    storageCombo->setObjectName("storageTypeCombo");
    storageCombo->addItem("File");
    storageCombo->addItem("PostgreSQL Database");
    
    QPushButton* settingsBtn = new QPushButton("DB Settings", storageWidget);
    settingsBtn->setObjectName("dbSettingsButton");
    settingsBtn->setEnabled(false); // Активируется только при выборе БД
    
    layout->addWidget(label);
    layout->addWidget(storageCombo);
    layout->addWidget(settingsBtn);
    layout->addStretch();
    
    // Добавляем в статус бар
    ui->statusbar->addPermanentWidget(storageWidget);
    
    // Подключаем сигналы
    connect(storageCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &MainWindow::onStorageTypeChanged);
    connect(settingsBtn, &QPushButton::clicked, this, &MainWindow::onDatabaseSettings);
}

void MainWindow::onStorageTypeChanged() {
    QComboBox* combo = findChild<QComboBox*>("storageTypeCombo");
    QPushButton* settingsBtn = findChild<QPushButton*>("dbSettingsButton");
    
    if (!combo) return;
    
    int index = combo->currentIndex();
    StorageType newType = (index == 0) ? StorageType::FILE : StorageType::DATABASE;
    
    // Включаем кнопку настроек только для БД
    if (settingsBtn) {
        settingsBtn->setEnabled(newType == StorageType::DATABASE);
    }
    
    if (newType != currentStorageType) {
        // Сохраняем текущие данные
        saveContacts();
        
        // Если выбрали БД - показываем настройки
        if (newType == StorageType::DATABASE) {
            onDatabaseSettings(); // Запрашиваем настройки
        } else {
            // Переключаем хранилище
            switchStorage(newType);
            
            // Загружаем данные из нового хранилища
            loadContacts();
        }
    }
}

void MainWindow::switchStorage(StorageType type) {
    currentStorageType = type;
    
    if (type == StorageType::FILE) {
        storage = std::make_unique<FileStorage>("data/contacts.txt");
        ui->statusLabel->setText("Using File Storage");
    } else {
        // Параметры по умолчанию, можно настроить через диалог
        storage = std::make_unique<DatabaseStorage>("localhost", 5432, "phonebook", "postgres", "postgres");
        
        // Проверяем подключение
        auto* dbStorage = dynamic_cast<DatabaseStorage*>(storage.get());
        if (dbStorage && dbStorage->isConnectionOpen()) {
            ui->statusLabel->setText("Using PostgreSQL Database");
        } else {
            QMessageBox::warning(this, "Database Connection Error",
                "Failed to connect to PostgreSQL database.\n"
                "Please check your database settings and ensure PostgreSQL is running.\n"
                "Switching back to File Storage.");
            
            // Возвращаемся к файловому хранилищу
            storage = std::make_unique<FileStorage>("data/contacts.txt");
            currentStorageType = StorageType::FILE;
            
            QComboBox* combo = findChild<QComboBox*>("storageTypeCombo");
            if (combo) {
                combo->blockSignals(true);
                combo->setCurrentIndex(0);
                combo->blockSignals(false);
            }
            
            ui->statusLabel->setText("Using File Storage");
        }
    }
}

void MainWindow::onDatabaseSettings() {
    // Диалог для настройки параметров подключения к БД
    bool ok;
    
    QString host = QInputDialog::getText(this, "Database Settings", 
                                         "Host:", QLineEdit::Normal, "localhost", &ok);
    if (!ok) {
        // Пользователь нажал Cancel - возвращаемся к File Storage
        QComboBox* combo = findChild<QComboBox*>("storageTypeCombo");
        if (combo) {
            combo->blockSignals(true);
            combo->setCurrentIndex(0);
            combo->blockSignals(false);
        }
        return;
    }
    
    int port = QInputDialog::getInt(this, "Database Settings", 
                                    "Port:", 5432, 1, 65535, 1, &ok);
    if (!ok) {
        QComboBox* combo = findChild<QComboBox*>("storageTypeCombo");
        if (combo) {
            combo->blockSignals(true);
            combo->setCurrentIndex(0);
            combo->blockSignals(false);
        }
        return;
    }
    
    QString dbName = QInputDialog::getText(this, "Database Settings", 
                                           "Database Name:", QLineEdit::Normal, "phonebook", &ok);
    if (!ok) {
        QComboBox* combo = findChild<QComboBox*>("storageTypeCombo");
        if (combo) {
            combo->blockSignals(true);
            combo->setCurrentIndex(0);
            combo->blockSignals(false);
        }
        return;
    }
    
    QString user = QInputDialog::getText(this, "Database Settings", 
                                         "Username:", QLineEdit::Normal, "postgres", &ok);
    if (!ok) {
        QComboBox* combo = findChild<QComboBox*>("storageTypeCombo");
        if (combo) {
            combo->blockSignals(true);
            combo->setCurrentIndex(0);
            combo->blockSignals(false);
        }
        return;
    }
    
    QString password = QInputDialog::getText(this, "Database Settings", 
                                             "Password:", QLineEdit::Password, "", &ok);
    if (!ok) {
        QComboBox* combo = findChild<QComboBox*>("storageTypeCombo");
        if (combo) {
            combo->blockSignals(true);
            combo->setCurrentIndex(0);
            combo->blockSignals(false);
        }
        return;
    }
    
    // сохраняем текущие данные
    saveContacts();
    
    // Создаем новое подключение с указанными параметрами
    storage = std::make_unique<DatabaseStorage>(
        host.toStdString(), port, dbName.toStdString(), 
        user.toStdString(), password.toStdString()
    );
    
    // Проверяем подключение
    auto* dbStorage = dynamic_cast<DatabaseStorage*>(storage.get());
    if (dbStorage && dbStorage->isConnectionOpen()) {
        QMessageBox::information(this, "Success", "Connected to database successfully!");
        currentStorageType = StorageType::DATABASE;
        ui->statusLabel->setText("Using PostgreSQL Database");
        loadContacts();
    } else {
        QMessageBox::critical(this, "Error", 
            "Failed to connect to database.\n\n"
            "Please check:\n"
            "• PostgreSQL is running\n"
            "• Database 'phonebook' exists\n"
            "• Username and password are correct\n\n"
            "Switching back to File Storage.");
        
        // Возвращаемся к файловому хранилищу
        storage = std::make_unique<FileStorage>("data/contacts.txt");
        currentStorageType = StorageType::FILE;
        
        QComboBox* combo = findChild<QComboBox*>("storageTypeCombo");
        if (combo) {
            combo->blockSignals(true);
            combo->setCurrentIndex(0);
            combo->blockSignals(false);
        }
        
        ui->statusLabel->setText("Using File Storage");
        loadContacts();
    }
}

void MainWindow::setupTable() {
    QStringList headers = {
        "First Name", "Last Name", "Middle Name", "Address",
        "Birth Date", "Email", "Phone Numbers"
    };

    ui->contactsTable->setColumnCount(headers.size());
    ui->contactsTable->setHorizontalHeaderLabels(headers);
    ui->contactsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    ui->contactsTable->horizontalHeader()->setStretchLastSection(true);
    ui->contactsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->contactsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->contactsTable->setSortingEnabled(true);
    ui->contactsTable->setAlternatingRowColors(true);
}

void MainWindow::loadContacts() {
    auto contacts = storage->load();
    phoneBook.clear();
    for (const auto& contact : contacts) {
        phoneBook.addContact(contact);
    }
    refreshTable();
    ui->statusLabel->setText(QString("Loaded %1 contacts").arg(contacts.size()));
}

void MainWindow::saveContacts() {
    if (storage->save(phoneBook.getAllContacts())) {
        ui->statusLabel->setText("Data saved successfully");
    } else {
        ui->statusLabel->setText("Error saving data");
    }
}

void MainWindow::refreshTable() {
    ui->contactsTable->setSortingEnabled(false);
    ui->contactsTable->setRowCount(0);
    const auto& contacts = phoneBook.getAllContacts();

    for (const auto& contact : contacts) {
        int row = ui->contactsTable->rowCount();
        ui->contactsTable->insertRow(row);

        ui->contactsTable->setItem(row, 0, new QTableWidgetItem(
            QString::fromStdString(contact.getFirstName())));
        ui->contactsTable->setItem(row, 1, new QTableWidgetItem(
            QString::fromStdString(contact.getLastName())));
        ui->contactsTable->setItem(row, 2, new QTableWidgetItem(
            QString::fromStdString(contact.getMiddleName())));
        ui->contactsTable->setItem(row, 3, new QTableWidgetItem(
            QString::fromStdString(contact.getAddress())));
        ui->contactsTable->setItem(row, 4, new QTableWidgetItem(
            QString::fromStdString(contact.getBirthDate())));
        ui->contactsTable->setItem(row, 5, new QTableWidgetItem(
            QString::fromStdString(contact.getEmail())));

        auto phones = contact.getPhoneNumbers();
        QString phonesStr;
        for (size_t i = 0; i < phones.size(); ++i) {
            if (i > 0) phonesStr += ", ";
            phonesStr += QString::fromStdString(phones[i]);
        }
        ui->contactsTable->setItem(row, 6, new QTableWidgetItem(phonesStr));
    }

    ui->contactsTable->setSortingEnabled(true);
    ui->statusLabel->setText(QString("Contacts: %1").arg(contacts.size()));
}

void MainWindow::onAddContact() {
    ContactDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        Contact contact = dialog.getContact();

        if (phoneBook.findContactByEmail(contact.getEmail()) != nullptr) {
            QMessageBox::warning(this, "Error", 
                "Email already exists. Please use a different email.");
            return;
        }

        if (phoneBook.addContact(contact)) {
            refreshTable();
            saveContacts();
            ui->statusLabel->setText("Contact added successfully");
        } else {
            QMessageBox::warning(this, "Error", 
                "Could not add contact. Data may be invalid.");
        }
    }
}

void MainWindow::onEditContact() {
    int row = ui->contactsTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Info", "Please select a contact to edit.");
        return;
    }

    QString originalEmail = ui->contactsTable->item(row, 5)->text();
    Contact* contact = phoneBook.findContactByEmail(originalEmail.toStdString());

    if (contact) {
        ContactDialog dialog(this, *contact);

        if (dialog.exec() == QDialog::Accepted) {
            Contact updated = dialog.getContact();

            QString newEmail = QString::fromStdString(updated.getEmail());
            if (newEmail != originalEmail) {
                if (phoneBook.findContactByEmail(updated.getEmail()) != nullptr) {
                    QMessageBox::warning(this, "Error", 
                        "Email already exists. Please use a different email.");
                    return;
                }
            }

            if (phoneBook.editContact(originalEmail.toStdString(), updated)) {
                refreshTable();
                saveContacts();
                ui->statusLabel->setText("Contact updated successfully");
            } else {
                QMessageBox::warning(this, "Error", "Could not update contact.");
            }
        }
    }
}

void MainWindow::onDeleteContact() {
    int row = ui->contactsTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Info", "Please select a contact to delete.");
        return;
    }

    QString email = ui->contactsTable->item(row, 5)->text();
    QString name = ui->contactsTable->item(row, 0)->text() + " " + 
                   ui->contactsTable->item(row, 1)->text();

    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Delete Contact",
        QString("Are you sure you want to delete contact:\n%1 (%2)?").arg(name).arg(email),
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes) {
        if (phoneBook.removeContact(email.toStdString())) {
            refreshTable();
            saveContacts();
            ui->statusLabel->setText("Contact deleted successfully");
        } else {
            QMessageBox::warning(this, "Error", "Could not delete contact.");
        }
    }
}

void MainWindow::onSearch() {
    QString query = ui->searchLineEdit->text().trimmed();
    if (query.isEmpty()) {
        refreshTable();
        return;
    }

    auto results = phoneBook.search(query.toStdString());

    ui->contactsTable->setSortingEnabled(false);
    ui->contactsTable->setRowCount(0);

    for (const auto& contact : results) {
        int row = ui->contactsTable->rowCount();
        ui->contactsTable->insertRow(row);

        ui->contactsTable->setItem(row, 0, new QTableWidgetItem(
            QString::fromStdString(contact.getFirstName())));
        ui->contactsTable->setItem(row, 1, new QTableWidgetItem(
            QString::fromStdString(contact.getLastName())));
        ui->contactsTable->setItem(row, 2, new QTableWidgetItem(
            QString::fromStdString(contact.getMiddleName())));
        ui->contactsTable->setItem(row, 3, new QTableWidgetItem(
            QString::fromStdString(contact.getAddress())));
        ui->contactsTable->setItem(row, 4, new QTableWidgetItem(
            QString::fromStdString(contact.getBirthDate())));
        ui->contactsTable->setItem(row, 5, new QTableWidgetItem(
            QString::fromStdString(contact.getEmail())));

        auto phones = contact.getPhoneNumbers();
        QString phonesStr;
        for (size_t i = 0; i < phones.size(); ++i) {
            if (i > 0) phonesStr += ", ";
            phonesStr += QString::fromStdString(phones[i]);
        }
        ui->contactsTable->setItem(row, 6, new QTableWidgetItem(phonesStr));
    }

    ui->contactsTable->setSortingEnabled(true);
    ui->statusLabel->setText(QString("Found %1 contacts").arg(results.size()));
}

void MainWindow::onSortChanged(int index) {
    switch (index) {
        case 0: phoneBook.sortByFirstName(); break;
        case 1: phoneBook.sortByLastName(); break;
        case 2: phoneBook.sortByMiddleName(); break;
        case 3: phoneBook.sortByAddress(); break;
        case 4: phoneBook.sortByBirthDate(); break;
        case 5: phoneBook.sortByEmail(); break;
    }
    refreshTable();
}

void MainWindow::onTableDoubleClick(const QModelIndex &index) {
    onEditContact();
}