#ifndef DELETESTUDENTDIALOG_H
#define DELETESTUDENTDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>
#include <QJsonObject>

#include "connection.h"

class DeleteStudentDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DeleteStudentDialog(Connection *connection, 
                                const QString &fullName = QString(),
                                const QString &group = QString(),
                                QWidget *parent = nullptr);

private slots:
    void onDeleteClicked();
    void onCancelClicked();

private:
    void setupUI();

    Connection *connection;
    
    // Поля ввода
    QLineEdit *fullNameEdit;
    QLineEdit *groupEdit;
    
    // Кнопки
    QPushButton *deleteButton;
    QPushButton *cancelButton;
    
    // Метки для предварительного просмотра
    QLabel *previewLabel;
};

#endif // DELETESTUDENTDIALOG_H