QT += core gui widgets sql

CONFIG += c++17
CONFIG -= app_bundle

TARGET = PhoneBook
TEMPLATE = app

# Указываем что все заголовочные файлы в папках src/
INCLUDEPATH += $$PWD/src

# Исходные файлы
SOURCES += \
    src/main.cpp \
    src/core/Contact.cpp \
    src/core/PhoneBook.cpp \
    src/validation/Validator.cpp \
    src/storage/FileStorage.cpp \
    src/storage/DatabaseStorage.cpp \
    src/utils/StringUtils.cpp \
    src/gui/MainWindow.cpp \
    src/gui/ContactDialog.cpp

# Заголовочные файлы
HEADERS += \
    src/core/Contact.h \
    src/core/PhoneBook.h \
    src/validation/Validator.h \
    src/storage/IStorage.h \
    src/storage/FileStorage.h \
    src/storage/DatabaseStorage.h \
    src/utils/StringUtils.h \
    src/gui/MainWindow.h \
    src/gui/ContactDialog.h

# UI файлы
FORMS += \
    forms/mainwindow.ui \
    forms/contactdialog.ui

# Ресурсы
RESOURCES +=

# Создаем папку данных при сборке
data.files = data
data.path = $$OUT_PWD
INSTALLS += data

# Для Qt 5.12
DEFINES += QT_DEPRECATED_WARNINGS

# Указываем стандарт C++ (важно)
QMAKE_CXXFLAGS += -std=c++17