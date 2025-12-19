#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QCheckBox>

#include "connection.h"

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(Connection *connection, QWidget *parent = nullptr);

    QString getUsername() const;
    QString getRole() const;
    bool isLoggedIn() const;

private slots:
    void onLoginClicked();

private:
    void setupUI();

    Connection *connection;
    QLineEdit *usernameEdit;
    QLineEdit *passwordEdit;
    QPushButton *loginButton;
    QPushButton *cancelButton;
    QLabel *statusLabel;
    QCheckBox *showPasswordCheckBox;
    
    QString userRole;
    bool loggedIn;

    // Для асинхронной обработки ответа
    void sendLoginRequest();
};

#endif // LOGINDIALOG_H
