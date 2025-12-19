#ifndef GROUPVIEWDIALOG_H
#define GROUPVIEWDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableView>
#include <QStandardItemModel>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QFileDialog>
#include <QSortFilterProxyModel>
#include <QHeaderView>

#include "connection.h"

class GroupViewDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GroupViewDialog(Connection *connection, QWidget *parent = nullptr);

private slots:
    void onRefreshClicked();
    void onSaveReportClicked();

private:
    void setupUI();
    void loadStudentGroupView();
    void populateTable(const QJsonArray &studentGroups);

    Connection *connection;
    
    QVBoxLayout *mainLayout;
    QHBoxLayout *buttonLayout;
    
    QTableView *tableView;
    QStandardItemModel *model;
    QSortFilterProxyModel *proxyModel; // Для сортировки
    
    QPushButton *refreshButton;
    QPushButton *saveButton;
    
    QLabel *statusLabel;
    QProgressBar *progressBar;
};

#endif // GROUPVIEWDIALOG_H