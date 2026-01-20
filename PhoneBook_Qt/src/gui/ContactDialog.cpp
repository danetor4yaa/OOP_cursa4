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

    // подключаем валидацию в реальном времени
    connect(ui->firstNameEdit, &QLineEdit::textChanged, this, &ContactDialog::validateInput);
    connect(ui->lastNameEdit, &QLineEdit::textChanged, this, &ContactDialog::validateInput);
    connect(ui->emailEdit, &QLineEdit::textChanged, this, &ContactDialog::validateInput);
    connect(ui->birthDateEdit, &QDateEdit::dateChanged, this, &ContactDialog::validateInput);

    connect(ui->addPhoneButton, &QPushButton::clicked, this, &ContactDialog::onAddPhone);
    connect(ui->removePhoneButton, &QPushButton::clicked, this, &ContactDialog::onRemovePhone);

    // подключаем кнопки OK/Cancel
    connect(ui->buttonBox->button(QDialogButtonBox::Ok), &QPushButton::clicked,
            this, &ContactDialog::onOkClicked);
    connect(ui->buttonBox->button(QDialogButtonBox::Cancel), &QPushButton::clicked,
            this, &QDialog::reject);

    validateInput();
}

ContactDialog::~ContactDialog() {
    delete ui;
}

void ContactDialog::setupUi() {
    //настройка даты - устанавливаем максимальную дату как сегодня
    ui->birthDateEdit->setDisplayFormat("yyyy-MM-dd");
    ui->birthDateEdit->setDate(QDate::currentDate().addYears(-18)); // По умолчанию 18 лет назад
    ui->birthDateEdit->setMaximumDate(QDate::currentDate());
    ui->birthDateEdit->setCalendarPopup(true);
    
    // добавляем подсказки (tooltips)
    ui->firstNameEdit->setToolTip("Letters, digits, spaces and hyphens allowed. Must start with a letter.");
    ui->lastNameEdit->setToolTip("Letters, digits, spaces and hyphens allowed. Must start with a letter.");
    ui->middleNameEdit->setToolTip("Optional. Letters, digits, spaces and hyphens allowed.");
    ui->emailEdit->setToolTip("Example: user@example.com");
    ui->phoneEdit->setToolTip("Formats: +78121234567, 88121234567, +7(812)123-45-67, etc.");
}

void ContactDialog::fillForm(const Contact& contact) {
    if (contact.getFirstName().empty()) {
        return; // новый контакт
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
                "Phone number format is invalid.\n\n"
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
    QString errorMessage = validateForm();

    if (!errorMessage.isEmpty()) {
        // показываем сообщение об ошибке НЕ закрывая окно
        QMessageBox::warning(this, "Validation Error", 
            "Please correct the following errors:\n\n" + errorMessage);
        return; //не закрываем диалог
    }

    // если все валидно - закрываем окно с результатом Accepted
    accept();
}

QString ContactDialog::validateForm() {
    QString errorMessage;

    // поверка имени
    QString firstName = ui->firstNameEdit->text().trimmed();
    if (firstName.isEmpty()) {
        errorMessage += "• First name is required\n";
    } else if (!Validator::validateName(firstName.toStdString())) {
        errorMessage += "• First name: must start with letter, can contain letters, digits, spaces, hyphens\n";
    }

    // проверка фамилии
    QString lastName = ui->lastNameEdit->text().trimmed();
    if (lastName.isEmpty()) {
        errorMessage += "• Last name is required\n";
    } else if (!Validator::validateName(lastName.toStdString())) {
        errorMessage += "• Last name: must start with letter, can contain letters, digits, spaces, hyphens\n";
    }

    // проверка отчества (если заполнено)
    QString middleName = ui->middleNameEdit->text().trimmed();
    if (!middleName.isEmpty() && !Validator::validateName(middleName.toStdString())) {
        errorMessage += "• Middle name: must start with letter, can contain letters, digits, spaces, hyphens\n";
    }

    // проверка email
    QString email = ui->emailEdit->text().trimmed();
    if (email.isEmpty()) {
        errorMessage += "• Email is required\n";
    } else {
        std::string emailError = Validator::getEmailValidationMessage(email.toStdString());
        if (!emailError.empty()) {
            errorMessage += QString("• Email: %1\n").arg(QString::fromStdString(emailError));
        }
    }

    // проверка даты (если указана)
    QString birthDate = ui->birthDateEdit->date().toString("yyyy-MM-dd");
    if (!birthDate.isEmpty()) {
        std::string dateError = Validator::getDateValidationMessage(birthDate.toStdString());
        if (!dateError.empty()) {
            errorMessage += QString("• Birth date: %1\n").arg(QString::fromStdString(dateError));
        }
    }

    // проверка телефонов
    if (ui->phoneList->count() == 0) {
        errorMessage += "• At least one phone number is required\n";
    } else {
        // проверка всех телефоны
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
    //Проверяем валидность формы
    QString errorMsg = validateForm();
    bool isValid = errorMsg.isEmpty();
    
    QPushButton* okButton = ui->buttonBox->button(QDialogButtonBox::Ok);
    if (okButton) {
        okButton->setEnabled(isValid);
    }

    // подсвечиваем поля с ошибками
    QString firstName = ui->firstNameEdit->text().trimmed();
    QString lastName = ui->lastNameEdit->text().trimmed();
    QString middleName = ui->middleNameEdit->text().trimmed();
    QString email = ui->emailEdit->text().trimmed();
    QString birthDate = ui->birthDateEdit->date().toString("yyyy-MM-dd");

    // подсветка поля имени
    if (firstName.isEmpty() || !Validator::validateName(firstName.toStdString())) {
        ui->firstNameEdit->setStyleSheet("QLineEdit { border: 2px solid red; }");
    } else {
        ui->firstNameEdit->setStyleSheet("");
    }

    //подсветка поля фамилии
    if (lastName.isEmpty() || !Validator::validateName(lastName.toStdString())) {
        ui->lastNameEdit->setStyleSheet("QLineEdit { border: 2px solid red; }");
    } else {
        ui->lastNameEdit->setStyleSheet("");
    }

    // подсветка поля отчества (только если заполнено)
    if (!middleName.isEmpty() && !Validator::validateName(middleName.toStdString())) {
        ui->middleNameEdit->setStyleSheet("QLineEdit { border: 2px solid red; }");
    } else {
        ui->middleNameEdit->setStyleSheet("");
    }

    //подсветка поля email
    std::string emailError = Validator::getEmailValidationMessage(email.toStdString());
    if (email.isEmpty() || !emailError.empty()) {
        ui->emailEdit->setStyleSheet("QLineEdit { border: 2px solid red; }");
    } else {
        ui->emailEdit->setStyleSheet("");
    }

    //Подсветка поля даты
    std::string dateError = Validator::getDateValidationMessage(birthDate.toStdString());
    if (!birthDate.isEmpty() && !dateError.empty()) {
        ui->birthDateEdit->setStyleSheet("QDateEdit { border: 2px solid red; }");
    } else {
        ui->birthDateEdit->setStyleSheet("");
    }

    // пподсветка списка телефонов
    bool phonesValid = ui->phoneList->count() > 0;
    if (phonesValid) {
        // проверяем все телефоны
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

Contact ContactDialog::collectData() const {
    Contact contact;

    contact.setFirstName(ui->firstNameEdit->text().trimmed().toStdString());
    contact.setLastName(ui->lastNameEdit->text().trimmed().toStdString());
    contact.setMiddleName(ui->middleNameEdit->text().trimmed().toStdString());
    contact.setAddress(ui->addressEdit->text().trimmed().toStdString());

    // НОрмализуем email перед сохранением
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