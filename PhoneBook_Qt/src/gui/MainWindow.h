#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include "core/PhoneBook.h"
#include "storage/IStorage.h"
#include <memory>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

enum class StorageType {
    FILE,
    DATABASE
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onAddContact();
    void onEditContact();
    void onDeleteContact();
    void onSearch();
    void onSortChanged(int index);
    void onTableDoubleClick(const QModelIndex &index);
    void refreshTable();
    void onStorageTypeChanged();
    void onDatabaseSettings();

private:
    Ui::MainWindow *ui;
    PhoneBook phoneBook;
    std::unique_ptr<IStorage> storage;
    StorageType currentStorageType;
    
    void setupTable();
    void loadContacts();
    void saveContacts();
    void switchStorage(StorageType type);
    void setupStorageSelector();
};

#endif