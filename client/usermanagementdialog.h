#ifndef USERMANAGEMENTDIALOG_H
#define USERMANAGEMENTDIALOG_H

#include <QDialog>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QComboBox>
#include <QHeaderView>
#include <QGroupBox>

#include "connection.h"

class UserManagementDialog : public QDialog
{
    Q_OBJECT

public:
    explicit UserManagementDialog(Connection *connection, QWidget *parent = nullptr);

private slots:
    void loadUsers();
    void onCreateUserClicked();
    void onDeleteUserClicked();
    void onCurrentUserChanged();
    void onRoleChanged(int index);

private:
    void setupUI();
    void updateButtons();

    Connection *connection;
    
    // Таблица пользователей
    QTableWidget *usersTable;
    
    // Панель управления
    QLineEdit *usernameEdit;
    QLineEdit *passwordEdit;
    QComboBox *roleCombo;
    QPushButton *createButton;
    QPushButton *deleteButton;
    QPushButton *refreshButton;
    QPushButton *closeButton;
    
    QLabel *statusLabel;
    
    // Информация о текущем пользователе
    int currentUserId;
    QString currentUsername;
    QString currentRole;
};

#endif // USERMANAGEMENTDIALOG_H