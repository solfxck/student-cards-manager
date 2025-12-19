#include "logindialog.h"
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonDocument>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QCheckBox>
#include <QSettings>

LoginDialog::LoginDialog(Connection *conn, QWidget *parent)
    : QDialog(parent)
    , connection(conn)
    , usernameEdit(nullptr)
    , passwordEdit(nullptr)
    , loginButton(nullptr)
    , cancelButton(nullptr)
    , statusLabel(nullptr)
    , showPasswordCheckBox(nullptr)
    , loggedIn(false)
{
    setupUI();
}

void LoginDialog::setupUI()
{
    setWindowTitle("Вход в систему");
    setModal(true);
    resize(300, 150);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Форма для ввода данных
    QFormLayout *formLayout = new QFormLayout();
    
    usernameEdit = new QLineEdit(this);
    usernameEdit->setPlaceholderText("Введите логин");
    formLayout->addRow("Логин:", usernameEdit);

    passwordEdit = new QLineEdit(this);
    passwordEdit->setPlaceholderText("Введите пароль");
    passwordEdit->setEchoMode(QLineEdit::Password);
    formLayout->addRow("Пароль:", passwordEdit);

    showPasswordCheckBox = new QCheckBox("Показать пароль", this);
    formLayout->addRow(showPasswordCheckBox);

    mainLayout->addLayout(formLayout);

    // Кнопки
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    
    loginButton = new QPushButton("Вход", this);
    cancelButton = new QPushButton("Отмена", this);
    
    buttonLayout->addWidget(loginButton);
    buttonLayout->addWidget(cancelButton);
    
    mainLayout->addLayout(buttonLayout);

    // Статусная метка
    statusLabel = new QLabel(this);
    statusLabel->setStyleSheet("color: red;");
    statusLabel->setVisible(false);
    mainLayout->addWidget(statusLabel);

    // Подключение сигналов
    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(showPasswordCheckBox, &QCheckBox::toggled, [this](bool checked) {
        passwordEdit->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    });

    // Установка фокуса на поле логина
    usernameEdit->setFocus();
}

void LoginDialog::onLoginClicked()
{
    QString username = usernameEdit->text().trimmed();
    QString password = passwordEdit->text();

    if (username.isEmpty()) {
        statusLabel->setText("Введите логин");
        statusLabel->setVisible(true);
        usernameEdit->setFocus();
        return;
    }

    if (password.isEmpty()) {
        statusLabel->setText("Введите пароль");
        statusLabel->setVisible(true);
        passwordEdit->setFocus();
        return;
    }

    // Отправляем запрос на сервер через новый метод
    QJsonObject response = connection->login(username, password);

    if (response["status"].toString() == "success") {
        userRole = response["role"].toString();
        loggedIn = true;
        
        statusLabel->setText("Успешный вход");
        statusLabel->setStyleSheet("color: green;");
        statusLabel->setVisible(true);
        
        // Закрываем диалог с результатом QDialog::Accepted
        accept();
    } else {
        QString errorMessage = response["message"].toString();
        if (errorMessage.isEmpty()) {
            errorMessage = "Ошибка аутентификации";
        }
        
        statusLabel->setText(errorMessage);
        statusLabel->setStyleSheet("color: red;");
        statusLabel->setVisible(true);
        
        // Очищаем поле пароля
        passwordEdit->clear();
        passwordEdit->setFocus();
    }
}

QString LoginDialog::getUsername() const
{
    return usernameEdit ? usernameEdit->text() : QString();
}

QString LoginDialog::getRole() const
{
    return userRole;
}

bool LoginDialog::isLoggedIn() const
{
    return loggedIn;
}