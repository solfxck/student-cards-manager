#include "logviewdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QDateEdit>
#include <QHeaderView>
#include <QGroupBox>
#include <QFormLayout>
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QDateTime>

LogViewDialog::LogViewDialog(Connection *conn, QWidget *parent)
    : QDialog(parent)
    , connection(conn)
    , logsTable(nullptr)
    , userFilterEdit(nullptr)
    , dateFromEdit(nullptr)
    , dateToEdit(nullptr)
    , refreshButton(nullptr)
    , closeButton(nullptr)
    , statusLabel(nullptr)
{
    setupUI();
    loadLogs();
}

void LogViewDialog::setupUI()
{
    setWindowTitle("Просмотр логов аудита");
    setModal(true);
    resize(800, 500);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Таблица логов
    logsTable = new QTableWidget(this);
    logsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    logsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    logsTable->setEditTriggers(QAbstractItemView::NoEditTriggers); // Только для чтения
    logsTable->setColumnCount(5);
    logsTable->setHorizontalHeaderLabels({"ID", "Пользователь", "Действие", "Дата", "Описание"});
    logsTable->horizontalHeader()->setStretchLastSection(true);
    
    mainLayout->addWidget(logsTable);

    // Панель фильтров
    QGroupBox *filterGroupBox = new QGroupBox("Фильтры", this);
    QFormLayout *filterLayout = new QFormLayout(filterGroupBox);

    userFilterEdit = new QLineEdit(this);
    userFilterEdit->setPlaceholderText("Фильтр по пользователю");
    filterLayout->addRow("Пользователь:", userFilterEdit);

    dateFromEdit = new QDateEdit(this);
    dateFromEdit->setDate(QDate::currentDate().addDays(-30)); // Последние 30 дней
    dateFromEdit->setDisplayFormat("dd.MM.yyyy");
    dateFromEdit->setCalendarPopup(true);
    filterLayout->addRow("Дата с:", dateFromEdit);

    dateToEdit = new QDateEdit(this);
    dateToEdit->setDate(QDate::currentDate());
    dateToEdit->setDisplayFormat("dd.MM.yyyy");
    dateToEdit->setCalendarPopup(true);
    filterLayout->addRow("Дата по:", dateToEdit);

    mainLayout->addWidget(filterGroupBox);

    // Кнопки управления
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    
    refreshButton = new QPushButton("Обновить", this);
    closeButton = new QPushButton("Закрыть", this);
    
    buttonLayout->addStretch();
    buttonLayout->addWidget(refreshButton);
    buttonLayout->addWidget(closeButton);
    
    mainLayout->addLayout(buttonLayout);

    // Статусная метка
    statusLabel = new QLabel(this);
    statusLabel->setStyleSheet("color: blue;");
    mainLayout->addWidget(statusLabel);

    // Подключение сигналов
    connect(refreshButton, &QPushButton::clicked, this, &LogViewDialog::onRefreshClicked);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(userFilterEdit, &QLineEdit::textChanged, this, &LogViewDialog::onFilterChanged);
    connect(dateFromEdit, &QDateEdit::dateChanged, this, &LogViewDialog::onFilterChanged);
    connect(dateToEdit, &QDateEdit::dateChanged, this, &LogViewDialog::onFilterChanged);
}

void LogViewDialog::loadLogs()
{
    // Загружаем логи аудита через новый метод
    QJsonArray logs = connection->getAuditLog(connection->getSessionToken());
    
    logsTable->setRowCount(logs.size());
    
    for (int i = 0; i < logs.size(); i++) {
        QJsonObject log = logs[i].toObject();
        
        QTableWidgetItem *idItem = new QTableWidgetItem(QString::number(log["id"].toInt()));
        QTableWidgetItem *userItem = new QTableWidgetItem(log["user"].toString());
        QTableWidgetItem *actionItem = new QTableWidgetItem(log["action"].toString());
        QTableWidgetItem *dateItem = new QTableWidgetItem(log["timestamp"].toString());
        QTableWidgetItem *descItem = new QTableWidgetItem(log["description"].toString());
        
        logsTable->setItem(i, 0, idItem);
        logsTable->setItem(i, 1, userItem);
        logsTable->setItem(i, 2, actionItem);
        logsTable->setItem(i, 3, dateItem);
        logsTable->setItem(i, 4, descItem);
    }
    
    statusLabel->setText(QString("Загружено %1 записей лога").arg(logs.size()));
}

void LogViewDialog::onRefreshClicked()
{
    loadLogs();
}

void LogViewDialog::onFilterChanged()
{
    // В реальной реализации здесь будет фильтрация логов
    // Сейчас просто обновляем список
    loadLogs();
}