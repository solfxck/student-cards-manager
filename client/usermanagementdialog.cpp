#include "usermanagementdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>

UserManagementDialog::UserManagementDialog(Connection *conn, QWidget *parent)
    : QDialog(parent)
    , connection(conn)
    , usersTable(nullptr)
    , usernameEdit(nullptr)
    , passwordEdit(nullptr)
    , roleCombo(nullptr)
    , createButton(nullptr)
    , deleteButton(nullptr)
    , refreshButton(nullptr)
    , closeButton(nullptr)
    , statusLabel(nullptr)
    , currentUserId(-1)
{
    setupUI();
    loadUsers();
}

void UserManagementDialog::setupUI()
{
    setWindowTitle("Управление пользователями");
    setModal(true);
    resize(600, 400);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Таблица пользователей
    usersTable = new QTableWidget(this);
    usersTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    usersTable->setSelectionMode(QAbstractItemView::SingleSelection);
    usersTable->setEditTriggers(QAbstractItemView::NoEditTriggers); // Только для чтения
    usersTable->setColumnCount(3);
    usersTable->setHorizontalHeaderLabels({"ID", "Логин", "Роль"});
    usersTable->horizontalHeader()->setStretchLastSection(true);
    
    connect(usersTable->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &UserManagementDialog::onCurrentUserChanged);

    mainLayout->addWidget(usersTable);

    // Форма для создания/редактирования пользователя
    QGroupBox *formGroupBox = new QGroupBox("Новый пользователь", this);
    QVBoxLayout *formLayout = new QVBoxLayout(formGroupBox);

    QFormLayout *inputLayout = new QFormLayout();
    
    usernameEdit = new QLineEdit(this);
    usernameEdit->setPlaceholderText("Введите логин");
    inputLayout->addRow("Логин:", usernameEdit);

    passwordEdit = new QLineEdit(this);
    passwordEdit->setPlaceholderText("Введите пароль");
    passwordEdit->setEchoMode(QLineEdit::Password);
    inputLayout->addRow("Пароль:", passwordEdit);

    roleCombo = new QComboBox(this);
    roleCombo->addItem("Оператор", "operator");
    roleCombo->addItem("Администратор", "admin");
    inputLayout->addRow("Роль:", roleCombo);

    formLayout->addLayout(inputLayout);

    // Кнопки управления
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    
    createButton = new QPushButton("Создать", this);
    deleteButton = new QPushButton("Удалить", this);
    refreshButton = new QPushButton("Обновить", this);
    closeButton = new QPushButton("Закрыть", this);
    
    buttonLayout->addWidget(createButton);
    buttonLayout->addWidget(deleteButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(refreshButton);
    buttonLayout->addWidget(closeButton);
    
    formLayout->addLayout(buttonLayout);

    mainLayout->addWidget(formGroupBox);

    // Статусная метка
    statusLabel = new QLabel(this);
    statusLabel->setStyleSheet("color: blue;");
    mainLayout->addWidget(statusLabel);

    // Подключение сигналов
    connect(createButton, &QPushButton::clicked, this, &UserManagementDialog::onCreateUserClicked);
    connect(deleteButton, &QPushButton::clicked, this, &UserManagementDialog::onDeleteUserClicked);
    connect(refreshButton, &QPushButton::clicked, this, &UserManagementDialog::loadUsers);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(roleCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &UserManagementDialog::onRoleChanged);

    updateButtons();
}

void UserManagementDialog::loadUsers()
{
    // Загружаем список пользователей через новый метод
    QJsonArray users = connection->getAllUsers(connection->getSessionToken());
    
    usersTable->setRowCount(users.size());
    
    for (int i = 0; i < users.size(); i++) {
        QJsonObject user = users[i].toObject();
        
        QTableWidgetItem *idItem = new QTableWidgetItem(QString::number(user["id"].toInt()));
        QTableWidgetItem *loginItem = new QTableWidgetItem(user["login"].toString());
        QTableWidgetItem *roleItem = new QTableWidgetItem(user["role"].toString());
        
        usersTable->setItem(i, 0, idItem);
        usersTable->setItem(i, 1, loginItem);
        usersTable->setItem(i, 2, roleItem);
    }
    
    statusLabel->setText(QString("Загружено %1 пользователей").arg(users.size()));
}

void UserManagementDialog::onCreateUserClicked()
{
    QString username = usernameEdit->text().trimmed();
    QString password = passwordEdit->text();
    QString role = roleCombo->currentData().toString();

    if (username.isEmpty()) {
        statusLabel->setText("Введите логин");
        usernameEdit->setFocus();
        return;
    }

    if (password.isEmpty()) {
        statusLabel->setText("Введите пароль");
        passwordEdit->setFocus();
        return;
    }

    // Отправляем запрос на создание оператора через новый метод
    QJsonObject response = connection->createOperator(connection->getSessionToken(), username, password);

    if (response["status"].toString() == "success") {
        statusLabel->setText("Пользователь успешно создан");
        usernameEdit->clear();
        passwordEdit->clear();
        loadUsers(); // Обновляем список пользователей
    } else {
        QString errorMessage = response["message"].toString();
        if (errorMessage.isEmpty()) {
            errorMessage = "Ошибка создания пользователя";
        }
        statusLabel->setText(errorMessage);
    }
}

void UserManagementDialog::onDeleteUserClicked()
{
    // Получаем выделенную строку
    QList<QTableWidgetItem*> selectedItems = usersTable->selectedItems();
    if (selectedItems.isEmpty()) {
        statusLabel->setText("Выберите пользователя для удаления");
        return;
    }

    int row = selectedItems.first()->row();
    QTableWidgetItem *idItem = usersTable->item(row, 0); // ID
    QTableWidgetItem *loginItem = usersTable->item(row, 1); // Логин
    QTableWidgetItem *roleItem = usersTable->item(row, 2); // Роль
    
    int userId = idItem->text().toInt();
    QString login = loginItem->text();
    QString role = roleItem->text();

    if (login == "admin" && role == "admin") {
        statusLabel->setText("Нельзя удалить администратора по умолчанию");
        return;
    }

    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "Подтверждение",
                                  QString("Удалить пользователя '%1'?").arg(login),
                                  QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        // Отправляем запрос на удаление пользователя
        QJsonObject response = connection->deleteUser(connection->getSessionToken(), userId);

        if (response["status"].toString() == "success") {
            statusLabel->setText("Пользователь успешно удален");
            loadUsers(); // Обновляем список пользователей
        } else {
            QString errorMessage = response["message"].toString();
            if (errorMessage.isEmpty()) {
                errorMessage = "Ошибка удаления пользователя";
            }
            statusLabel->setText(errorMessage);
        }
    }
}

void UserManagementDialog::onCurrentUserChanged()
{
    updateButtons();
}

void UserManagementDialog::onRoleChanged(int index)
{
    Q_UNUSED(index)
}

void UserManagementDialog::updateButtons()
{
    QList<QTableWidgetItem*> selectedItems = usersTable->selectedItems();
    bool hasSelection = !selectedItems.isEmpty();
    
    if (hasSelection) {
        int row = selectedItems.first()->row();
        QTableWidgetItem *loginItem = usersTable->item(row, 1); // Логин
        QTableWidgetItem *roleItem = usersTable->item(row, 2); // Роль
        QString login = loginItem->text();
        QString role = roleItem->text();
        
        // Кнопка удаления доступна, если выбран не администратор по умолчанию
        deleteButton->setEnabled(!(login == "admin" && role == "admin"));
    } else {
        deleteButton->setEnabled(false);
    }
}