#ifndef LOGVIEWDIALOG_H
#define LOGVIEWDIALOG_H

#include <QDialog>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QDateEdit>
#include <QGroupBox>
#include <QFormLayout>

#include "connection.h"

class LogViewDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LogViewDialog(Connection *connection, QWidget *parent = nullptr);

private slots:
    void loadLogs();
    void onRefreshClicked();
    void onFilterChanged();

private:
    void setupUI();

    Connection *connection;
    
    // Таблица логов
    QTableWidget *logsTable;
    
    // Панель фильтров
    QLineEdit *userFilterEdit;
    QDateEdit *dateFromEdit;
    QDateEdit *dateToEdit;
    QPushButton *refreshButton;
    QPushButton *closeButton;
    
    QLabel *statusLabel;
};

#endif // LOGVIEWDIALOG_H