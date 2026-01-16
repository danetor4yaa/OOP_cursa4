#include "gui/ContactDialog.h"
#include "ui_contactdialog.h"
#include "validation/Validator.h"
#include <QMessageBox>
#include <QListWidgetItem>
#include <QDate>
#include <QPushButton>
#include <QRegExpValidator>

ContactDialog::ContactDialog(QWidget *parent, const Contact& contact)
    : QDialog(parent)
    , ui(new Ui::ContactDialog)
    , originalContact(contact)
{
    ui->setupUi(this);
    setupUi();
    fillForm(contact);
    
    // Подключаем валидацию в реальном времени
    connect(ui->firstNameEdit, &QLineEdit::textChanged, this, &ContactDialog::validateInput);
    connect(ui->lastNameEdit, &QLineEdit::textChanged, this, &ContactDialog::validateInput);
    connect(ui->emailEdit, &QLineEdit::textChanged, this, &ContactDialog::validateInput);
    connect(ui->birthDateEdit, &QDateEdit::dateChanged, this, &ContactDialog::validateInput);
    
    connect(ui->addPhoneButton, &QPushButton::clicked, this, &ContactDialog::onAddPhone);
    connect(ui->removePhoneButton, &QPushButton::clicked, this, &ContactDialog::onRemovePhone);
    
    // Отключаем автоматическое закрытие при нажатии OK
    ui->buttonBox->button(QDialogButtonBox::Ok)->setEnabled(false);
    connect(ui->buttonBox->button(QDialogButtonBox::Ok), &QPushButton::clicked,
            this, &ContactDialog::onOkClicked);
    connect(ui->buttonBox->button(QDialogButtonBox::Cancel), &QPushButton::clicked,
            this, &ContactDialog::reject);
    
    validateInput();
}

ContactDialog::~ContactDialog() {
    delete ui;
}

void ContactDialog::setupUi() {
    // Настройка валидаторов
    QRegExp nameRegex("^[A-Za-zА-Яа-яЁё][A-Za-zА-Яа-яЁё0-9\\s\\-]*[A-Za-zА-Яа-яЁё0-9]$");
    QRegExpValidator* nameValidator = new QRegExpValidator(nameRegex, this);
    
    ui->firstNameEdit->setValidator(nameValidator);
    ui->lastNameEdit->setValidator(nameValidator);
    ui->middleNameEdit->setValidator(nameValidator);
    
    // Настройка даты - устанавливаем максимальную дату как сегодня
    ui->birthDateEdit->setDisplayFormat("yyyy-MM-dd");
    ui->birthDateEdit->setDate(QDate::currentDate().addYears(-18)); // По умолчанию 18 лет назад
    ui->birthDateEdit->setMaximumDate(QDate::currentDate());
    ui->birthDateEdit->setCalendarPopup(true);
    
    // Валидатор для email - разрешаем все символы для ввода
    // Фактическую проверку будем делать при сохранении через Validator
    // QRegExp emailRegex("[A-Za-z0-9@\\.]*"); // Разрешаем латинские буквы, цифры, @ и точку
    // QRegExpValidator* emailValidator = new QRegExpValidator(emailRegex, this);
    // ui->emailEdit->setValidator(emailValidator);
    
    // ИЛИ лучше вообще убрать валидатор, чтобы не мешать вводу
    // А проверять только при сохранении через Validator::validateEmail()
    ui->emailEdit->setValidator(nullptr); // Убираем ограничивающий валидатор
}

void ContactDialog::fillForm(const Contact& contact) {
    if (contact.getFirstName().empty()) {
        return; // Новый контакт
    }
    
    ui->firstNameEdit->setText(QString::fromStdString(contact.getFirstName()));
    ui->lastNameEdit->setText(QString::fromStdString(contact.getLastName()));
    ui->middleNameEdit->setText(QString::fromStdString(contact.getMiddleName()));
    ui->addressEdit->setText(QString::fromStdString(contact.getAddress()));
    ui->emailEdit->setText(QString::fromStdString(contact.getEmail()));
    
    if (!contact.getBirthDate().empty()) {
        QDate birthDate = QDate::fromString(
            QString::fromStdString(contact.getBirthDate()), "yyyy-MM-dd");
        if (birthDate.isValid()) {
            ui->birthDateEdit->setDate(birthDate);
        }
    }
    
    auto phones = contact.getPhoneNumbers();
    for (const auto& phone : phones) {
        ui->phoneList->addItem(QString::fromStdString(phone));
    }
}

Contact ContactDialog::getContact() const {
    return collectData();
}

void ContactDialog::onAddPhone() {
    QString phone = ui->phoneEdit->text().trimmed();
    if (!phone.isEmpty()) {
        if (Validator::validatePhone(phone.toStdString())) {
            ui->phoneList->addItem(phone);
            ui->phoneEdit->clear();
            validateInput();
        } else {
            QMessageBox::warning(this, "Invalid Phone", 
                "Phone number format is invalid.\n"
                "Valid formats:\n"
                "+78121234567\n"
                "88121234567\n"
                "+7(812)1234567\n"
                "8(812)1234567\n"
                "+7(812)123-45-67\n"
                "8(812)123-45-67");
        }
    }
}

void ContactDialog::onRemovePhone() {
    int row = ui->phoneList->currentRow();
    if (row >= 0) {
        delete ui->phoneList->takeItem(row);
        validateInput();
    }
}

void ContactDialog::onOkClicked() {
    QString errorMessage = validateFormDetailed();
    
    if (!errorMessage.isEmpty()) {
        // Показываем сообщение об ошибке НЕ закрывая окно
        QMessageBox::warning(this, "Validation Error", 
            "Please correct the following errors:\n\n" + errorMessage);
        return; // Не закрываем диалог
    }
    
    // Если все валидно - закрываем окно с результатом Accepted
    accept();
}

QString ContactDialog::validateFormDetailed() {
    QString errorMessage;
    
    // Проверка имени
    QString firstName = ui->firstNameEdit->text().trimmed();
    if (firstName.isEmpty()) {
        errorMessage += "• First name is required\n";
    } else if (!Validator::validateName(firstName.toStdString())) {
        errorMessage += "• First name: must start with letter, can contain letters, digits, spaces, hyphens\n";
    }
    
    // Проверка фамилии
    QString lastName = ui->lastNameEdit->text().trimmed();
    if (lastName.isEmpty()) {
        errorMessage += "• Last name is required\n";
    } else if (!Validator::validateName(lastName.toStdString())) {
        errorMessage += "• Last name: must start with letter, can contain letters, digits, spaces, hyphens\n";
    }
    
    // Проверка email
    QString email = ui->emailEdit->text().trimmed();
    if (email.isEmpty()) {
        errorMessage += "• Email is required\n";
    } else {
        std::string emailError = Validator::getEmailValidationMessage(email.toStdString());
        if (!emailError.empty()) {
            errorMessage += QString("• Email: %1\n").arg(QString::fromStdString(emailError));
        }
    }
    
    // Проверка даты (если указана)
    QString birthDate = ui->birthDateEdit->date().toString("yyyy-MM-dd");
    if (!birthDate.isEmpty()) {
        std::string dateError = Validator::getDateValidationMessage(birthDate.toStdString());
        if (!dateError.empty()) {
            errorMessage += QString("• Birth date: %1\n").arg(QString::fromStdString(dateError));
        }
    }
    
    // Проверка телефонов
    if (ui->phoneList->count() == 0) {
        errorMessage += "• At least one phone number is required\n";
    } else {
        // Проверяем все телефоны
        for (int i = 0; i < ui->phoneList->count(); ++i) {
            QString phone = ui->phoneList->item(i)->text();
            if (!Validator::validatePhone(phone.toStdString())) {
                errorMessage += QString("• Phone number '%1' is invalid\n").arg(phone);
            }
        }
    }
    
    return errorMessage;
}

void ContactDialog::validateInput() {
    // Проверяем валидность формы
    bool isValid = validateForm();
    QPushButton* okButton = ui->buttonBox->button(QDialogButtonBox::Ok);
    if (okButton) {
        okButton->setEnabled(isValid);
    }
    
    // Подсвечиваем поля с ошибками
    QString firstName = ui->firstNameEdit->text().trimmed();
    QString lastName = ui->lastNameEdit->text().trimmed();
    QString email = ui->emailEdit->text().trimmed();
    QString birthDate = ui->birthDateEdit->date().toString("yyyy-MM-dd");
    
    // Подсветка поля имени
    if (firstName.isEmpty() || !Validator::validateName(firstName.toStdString())) {
        ui->firstNameEdit->setStyleSheet("QLineEdit { border: 2px solid red; }");
    } else {
        ui->firstNameEdit->setStyleSheet("");
    }
    
    // Подсветка поля фамилии
    if (lastName.isEmpty() || !Validator::validateName(lastName.toStdString())) {
        ui->lastNameEdit->setStyleSheet("QLineEdit { border: 2px solid red; }");
    } else {
        ui->lastNameEdit->setStyleSheet("");
    }
    
    // Подсветка поля email
    std::string emailError = Validator::getEmailValidationMessage(email.toStdString());
    if (email.isEmpty() || !emailError.empty()) {
        ui->emailEdit->setStyleSheet("QLineEdit { border: 2px solid red; }");
    } else {
        ui->emailEdit->setStyleSheet("");
    }
    
    // Подсветка поля даты
    std::string dateError = Validator::getDateValidationMessage(birthDate.toStdString());
    if (!birthDate.isEmpty() && !dateError.empty()) {
        ui->birthDateEdit->setStyleSheet("QDateEdit { border: 2px solid red; }");
    } else {
        ui->birthDateEdit->setStyleSheet("");
    }
    
    // Подсветка списка телефонов
    bool phonesValid = ui->phoneList->count() > 0;
    if (phonesValid) {
        // Проверяем все телефоны
        for (int i = 0; i < ui->phoneList->count(); ++i) {
            QString phone = ui->phoneList->item(i)->text();
            if (!Validator::validatePhone(phone.toStdString())) {
                phonesValid = false;
                break;
            }
        }
    }
    
    if (!phonesValid) {
        ui->phoneList->setStyleSheet("QListWidget { border: 2px solid red; }");
    } else {
        ui->phoneList->setStyleSheet("");
    }
}

bool ContactDialog::validateForm() const {
    // Проверка обязательных полей
    QString firstName = ui->firstNameEdit->text().trimmed();
    if (firstName.isEmpty()) {
        return false;
    }
    
    if (!Validator::validateName(firstName.toStdString())) {
        return false;
    }
    
    QString lastName = ui->lastNameEdit->text().trimmed();
    if (lastName.isEmpty()) {
        return false;
    }
    
    if (!Validator::validateName(lastName.toStdString())) {
        return false;
    }
    
    // Проверка email
    QString email = ui->emailEdit->text().trimmed();
    if (email.isEmpty()) {
        return false;
    }
    
    std::string emailError = Validator::getEmailValidationMessage(email.toStdString());
    if (!emailError.empty()) {
        return false;
    }
    
    // Проверка даты рождения
    QString birthDate = ui->birthDateEdit->date().toString("yyyy-MM-dd");
    if (!birthDate.isEmpty()) {
        std::string dateError = Validator::getDateValidationMessage(birthDate.toStdString());
        if (!dateError.empty()) {
            return false;
        }
    }
    
    // Проверка телефонных номеров
    if (ui->phoneList->count() == 0) {
        return false;
    }
    
    // Проверяем все телефонные номера
    for (int i = 0; i < ui->phoneList->count(); ++i) {
        QString phone = ui->phoneList->item(i)->text();
        if (!Validator::validatePhone(phone.toStdString())) {
            return false;
        }
    }
    
    return true;
}

Contact ContactDialog::collectData() const {
    Contact contact;
    
    contact.setFirstName(ui->firstNameEdit->text().trimmed().toStdString());
    contact.setLastName(ui->lastNameEdit->text().trimmed().toStdString());
    contact.setMiddleName(ui->middleNameEdit->text().trimmed().toStdString());
    contact.setAddress(ui->addressEdit->text().trimmed().toStdString());
    
    // Нормализуем email перед сохранением
    std::string email = ui->emailEdit->text().trimmed().toStdString();
    contact.setEmail(Validator::normalizeEmail(email));
    
    QString birthDate = ui->birthDateEdit->date().toString("yyyy-MM-dd");
    contact.setBirthDate(birthDate.toStdString());
    
    std::vector<std::string> phones;
    for (int i = 0; i < ui->phoneList->count(); ++i) {
        phones.push_back(ui->phoneList->item(i)->text().toStdString());
    }
    contact.setPhoneNumbers(phones);
    
    return contact;
}