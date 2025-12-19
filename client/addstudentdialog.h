#ifndef ADDSTUDENTDIALOG_H
#define ADDSTUDENTDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QMessageBox>
#include <QJsonObject>
#include <QDateEdit>

#include "connection.h"

class AddStudentDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AddStudentDialog(Connection *connection, QWidget *parent = nullptr);

private slots:
    void onOkClicked();
    void onCancelClicked();
    void validateInput();

private:
    void setupUI();

    Connection *connection;
    
    // Поля ввода
    QLineEdit *lastNameEdit;
    QLineEdit *firstNameEdit;
    QLineEdit *patronymicEdit;
    QDateEdit *birthDateEdit;
    QDateEdit *admissionDateEdit;
    QComboBox *courseCombo;
    QLineEdit *groupEdit;
    QLineEdit *facultyEdit;
    QDoubleSpinBox *scholarshipSpin;
    QCheckBox *dormitoryCheck;
    QLineEdit *studentCardEdit;
    
    // Кнопки
    QPushButton *okButton;
    QPushButton *cancelButton;
    
    // Валидация
    QLabel *validationLabel;
};

#endif // ADDSTUDENTDIALOG_H