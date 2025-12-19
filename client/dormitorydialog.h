#ifndef DORMITORYDIALOG_H
#define DORMITORYDIALOG_H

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

#include <QHeaderView>
#include <QFileDialog>

#include "connection.h"

class DormitoryDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DormitoryDialog(Connection *connection, QWidget *parent = nullptr);

private slots:
    void onRefreshClicked();
    void onSaveReportClicked();

private:
    void setupUI();
    void loadDormitoryStudents();
    void populateTable(const QJsonArray &students);
    void updateStatistics(const QJsonArray &students);

    Connection *connection;
    
    QVBoxLayout *mainLayout;
    QHBoxLayout *buttonLayout;
    
    QTableView *tableView;
    QStandardItemModel *model;
    
    QPushButton *refreshButton;
    QPushButton *saveButton;
    
    QLabel *statusLabel;
    QLabel *statsLabel;
    QProgressBar *progressBar;
};

#endif // DORMITORYDIALOG_H