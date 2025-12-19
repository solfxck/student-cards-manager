#ifndef UPDATESCHOLARSHIPDIALOG_H
#define UPDATESCHOLSHIPDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QMessageBox>
#include <QJsonObject>

#include "connection.h"

class UpdateScholarshipDialog : public QDialog
{
    Q_OBJECT

public:
    explicit UpdateScholarshipDialog(Connection *connection,
                                   const QString &fullName = QString(),
                                   const QString &group = QString(),
                                   double currentScholarship = 0.0,
                                   QWidget *parent = nullptr);

private slots:
    void onUpdateClicked();
    void onCancelClicked();
    void validateInput();

private:
    void setupUI();

    Connection *connection;
    
    // Поля ввода
    QLineEdit *fullNameEdit;
    QLineEdit *groupEdit;
    QDoubleSpinBox *newScholarshipSpin;
    
    // Кнопки
    QPushButton *updateButton;
    QPushButton *cancelButton;
    
    // Метки
    QLabel *currentScholarshipLabel;
    QLabel *validationLabel;
    
    // Данные студента
    QString studentFullName;
    QString studentGroup;
    double currentScholarshipAmount;
};

#endif // UPDATESCHOLARSHIPDIALOG_H