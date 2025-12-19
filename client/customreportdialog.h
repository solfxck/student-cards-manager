#ifndef CUSTOMREPORTDIALOG_H
#define CUSTOMREPORTDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QProgressBar>
#include <QMessageBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QJsonArray>
#include "connection.h"

class CustomReportDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CustomReportDialog(Connection *conn, QWidget *parent = nullptr);

private slots:
    void onGenerateReportClicked();
    void onSaveReportClicked();
    void onRefreshClicked();

private:
    void setupUI();
    void populateTable(const QJsonArray &students);
    void updateStatistics(const QJsonArray &students);
    void loadFiltersData();

    Connection *connection;
    
    // UI Elements
    QVBoxLayout *mainLayout;
    QGroupBox *filtersGroupBox;
    QGridLayout *filtersLayout;
    QLabel *nameFilterLabel;
    QLineEdit *nameFilterEdit;
    QLabel *courseFilterLabel;
    QSpinBox *courseFilterSpinBox;
    QLabel *groupFilterLabel;
    QComboBox *groupFilterCombo;
    QLabel *scholarshipMinLabel;
    QDoubleSpinBox *scholarshipMinSpinBox;
    QLabel *scholarshipMaxLabel;
    QDoubleSpinBox *scholarshipMaxSpinBox;
    QCheckBox *dormitoryFilterCheckBox;
    QLabel *academicYearFilterLabel;
    QComboBox *academicYearFilterCombo;
    
    QTableWidget *tableView;
    QHBoxLayout *buttonLayout;
    QPushButton *refreshButton;
    QPushButton *generateButton;
    QPushButton *saveButton;
    
    QLabel *statsLabel;
    QLabel *statusLabel;
    QProgressBar *progressBar;
    
    QJsonArray currentData;  // Store current data for saving
};

#endif // CUSTOMREPORTDIALOG_H