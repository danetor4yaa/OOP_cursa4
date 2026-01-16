#ifndef CONTACTDIALOG_H
#define CONTACTDIALOG_H

#include <QDialog>
#include "core/Contact.h"

QT_BEGIN_NAMESPACE
namespace Ui { class ContactDialog; }
QT_END_NAMESPACE

class ContactDialog : public QDialog {
    Q_OBJECT

public:
    explicit ContactDialog(QWidget *parent = nullptr, const Contact& contact = Contact());
    ~ContactDialog();
    
    Contact getContact() const;

private slots:
    void onAddPhone();
    void onRemovePhone();
    void validateInput();
    void onOkClicked();  // Новый слот для обработки нажатия OK

private:
    Ui::ContactDialog *ui;
    Contact originalContact;
    void setupUi();
    void fillForm(const Contact& contact);
    Contact collectData() const;
    bool validateForm() const;
    QString validateFormDetailed();
};

#endif