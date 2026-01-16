#include "gui/MainWindow.h"
#include "ui_mainwindow.h"
#include "gui/ContactDialog.h"
#include "validation/Validator.h"
#include <QMessageBox>
#include <QHeaderView>
#include <QFileInfo>
#include <QShortcut>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , storage(std::make_unique<FileStorage>("data/contacts.txt"))
{
    ui->setupUi(this);
    
    // Настройка интерфейса
    setupTable();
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
            "Phone Book Application\nVersion 1.0\n\nA simple contact management system with Qt GUI.");
    });
}

MainWindow::~MainWindow() {
    saveContacts();
    delete ui;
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
    ui->contactsTable->setSortingEnabled(false); // Отключаем сортировку при обновлении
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
    
    ui->contactsTable->setSortingEnabled(true); // Включаем сортировку обратно
    ui->statusLabel->setText(QString("Contacts: %1").arg(contacts.size()));
}

void MainWindow::onAddContact() {
    ContactDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        Contact contact = dialog.getContact();
        
        // Проверка уникальности email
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
        
        // Открываем диалог редактирования
        if (dialog.exec() == QDialog::Accepted) {
            Contact updated = dialog.getContact();
            
            // Проверяем изменился ли email
            QString newEmail = QString::fromStdString(updated.getEmail());
            if (newEmail != originalEmail) {
                // Проверяем уникальность нового email
                if (phoneBook.findContactByEmail(updated.getEmail()) != nullptr) {
                    QMessageBox::warning(this, "Error", 
                        "Email already exists. Please use a different email.");
                    return; // Не сохраняем изменения
                }
            }
            
            // Сохраняем изменения
            if (phoneBook.editContact(originalEmail.toStdString(), updated)) {
                refreshTable();
                saveContacts();
                ui->statusLabel->setText("Contact updated successfully");
            } else {
                QMessageBox::warning(this, "Error", "Could not update contact.");
            }
        }
        // Если пользователь нажал Cancel, ничего не делаем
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
        case 2: phoneBook.sortByEmail(); break;
    }
    refreshTable();
}

void MainWindow::onTableDoubleClick(const QModelIndex &index) {
    onEditContact();
}