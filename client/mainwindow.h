#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QStatusBar>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QWidget>
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonDocument>
#include <QTableView>
#include <QStandardItemModel>
#include <QLineEdit>
#include <QProgressBar>
#include <QComboBox>
#include <QCheckBox>

#include "connection.h"
#include "logindialog.h"
#include "usermanagementdialog.h"
#include "logviewdialog.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onAddStudent();
    void onDeleteStudent();
    void onUpdateScholarship();
    void onRefreshList();
    void onFindStudent();
    void onSelectionChanged();
    void onRefreshData();
    void onResetFilters();

private:
    void createMenus();
    void setupCentralWidget();
    void loadStudents();
    void populateTable(const QJsonArray &students);
    
    // Методы для работы с авторизацией
    void updateAuthUI();
    void onLogin();
    void onLogout();
    
    // Элементы UI для авторизации
    QAction *loginAction;
    QAction *logoutAction;
    QAction *userManagementAction;
    QAction *viewLogsAction;

    QWidget *centralWidget;
    Connection *connection;
    
    // Таблица и модель
    QTableView *tableView;
    QStandardItemModel *model;
    
    // Элементы управления
    QLineEdit *searchEdit;
    QPushButton *searchButton;
    QPushButton *addButton;
    QPushButton *deleteButton;
    QPushButton *updateScholarshipButton;
    QPushButton *refreshButton;
    QLabel *statusLabelMain;
    QProgressBar *progressBar;
    QComboBox *groupFilterCombo;
    QComboBox *courseFilterCombo;
    QComboBox *yearFilterCombo;
    QLineEdit *facultyFilterEdit;
    QLineEdit *scholarshipMinEdit;
    QLineEdit *scholarshipMaxEdit;
    QCheckBox *dormitoryFilterCheck;
    QPushButton *resetFiltersButton;
    
    // Меню
    QMenu *reportsMenu;
    QMenu *serviceMenu;
    
    // Действия
    QAction *firstCourseDormAction;
    QAction *studentGroupViewAction;
    QAction *customReportAction;
    QAction *settingsAction;
    QAction *refreshAction;
    QAction *exitAction;
};

#endif // MAINWINDOW_H