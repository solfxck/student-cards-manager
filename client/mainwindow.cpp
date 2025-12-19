#include "mainwindow.h"
#include "dormitorydialog.h"
#include "groupviewdialog.h"
#include "addstudentdialog.h"
#include "deletestudentdialog.h"
#include "updatescholarshipdialog.h"
#include "customreportdialog.h"
#include "studentdata.h"
#include <QMessageBox>
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QDoubleValidator>
#include <QDate>
#include <limits>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , centralWidget(new QWidget(this))
    , connection(new Connection(this))
    , tableView(nullptr)
    , model(new QStandardItemModel(this))
    , searchEdit(nullptr)
    , searchButton(nullptr)
    , addButton(nullptr)
    , deleteButton(nullptr)
    , updateScholarshipButton(nullptr)
    , refreshButton(nullptr)
    , statusLabelMain(nullptr)
    , progressBar(nullptr)
    , groupFilterCombo(nullptr)
    , courseFilterCombo(nullptr)
    , yearFilterCombo(nullptr)
    , facultyFilterEdit(nullptr)
    , scholarshipMinEdit(nullptr)
    , scholarshipMaxEdit(nullptr)
    , dormitoryFilterCheck(nullptr)
    , resetFiltersButton(nullptr)
{
    setupCentralWidget();
    createMenus();
    
    // Подключаем сигналы для обновления статуса
    connect(connection, &Connection::errorOccurred, [this](const QString &error) {
        // Не показываем сообщение об ошибке при каждом запросе, только обновляем статус
        statusLabelMain->setText("Ошибка: " + error);
    });
    
    setWindowTitle("Управление личными карточками студентов");
    resize(800, 600);
    
    // Загружаем список студентов
    loadStudents();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupCentralWidget()
{
    setCentralWidget(centralWidget);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    
    // Настройка строки поиска
    QVBoxLayout *searchLayout = new QVBoxLayout();
    
    // Верхний ряд - поиск по ФИО
    QHBoxLayout *searchRowLayout = new QHBoxLayout();
    
    QLabel *searchLabel = new QLabel("Поиск по ФИО:", this);
    searchEdit = new QLineEdit(this);
    searchButton = new QPushButton("Найти", this);
    
    searchRowLayout->addWidget(searchLabel);
    searchRowLayout->addWidget(searchEdit);
    searchRowLayout->addWidget(searchButton);
    
    // Нижний ряд - фильтры
    QGridLayout *filterGridLayout = new QGridLayout();
    
    QLabel *groupFilterLabel = new QLabel("Группа:", this);
    groupFilterCombo = new QComboBox(this);
    groupFilterCombo->addItem("Все", "");
    
    QLabel *courseFilterLabel = new QLabel("Курс:", this);
    courseFilterCombo = new QComboBox(this);
    courseFilterCombo->addItem("Все", "");
    for (int i = 1; i <= 6; ++i) {
        courseFilterCombo->addItem(QString::number(i), QString::number(i));
    }
    
    QLabel *yearFilterLabel = new QLabel("Учебный год:", this);
    yearFilterCombo = new QComboBox(this);
    yearFilterCombo->addItem("Все", "");
    yearFilterCombo->setEditable(true); // Позволяем вводить свои значения
    
    QLabel *facultyFilterLabel = new QLabel("Факультет:", this);
    facultyFilterEdit = new QLineEdit(this);
    facultyFilterEdit->setPlaceholderText("Например: ИИТ");
    
    QLabel *scholarshipFilterLabel = new QLabel("Стипендия:", this);
    scholarshipMinEdit = new QLineEdit(this);
    scholarshipMinEdit->setPlaceholderText("от");
    scholarshipMinEdit->setValidator(new QDoubleValidator(0, 999999, 2, this));
    
    QLabel *scholarshipToLabel = new QLabel("до", this);
    scholarshipMaxEdit = new QLineEdit(this);
    scholarshipMaxEdit->setPlaceholderText("до");
    scholarshipMaxEdit->setValidator(new QDoubleValidator(0, 99999, 2, this));
    
    dormitoryFilterCheck = new QCheckBox("Общежитие", this);
    dormitoryFilterCheck->setTristate(true);
    dormitoryFilterCheck->setCheckState(Qt::PartiallyChecked); // "Все" как частично отмеченное
    
    resetFiltersButton = new QPushButton("Сбросить фильтры", this);
    
    // Располагаем фильтры в сетке
    filterGridLayout->addWidget(groupFilterLabel, 0, 0);
    filterGridLayout->addWidget(groupFilterCombo, 0, 1);
    filterGridLayout->addWidget(courseFilterLabel, 0, 2);
    filterGridLayout->addWidget(courseFilterCombo, 0, 3);
    
    filterGridLayout->addWidget(yearFilterLabel, 1, 0);
    filterGridLayout->addWidget(yearFilterCombo, 1, 1);
    filterGridLayout->addWidget(facultyFilterLabel, 1, 2);
    filterGridLayout->addWidget(facultyFilterEdit, 1, 3);
    
    filterGridLayout->addWidget(scholarshipFilterLabel, 2, 0);
    filterGridLayout->addWidget(scholarshipMinEdit, 2, 1);
    filterGridLayout->addWidget(scholarshipToLabel, 2, 2);
    filterGridLayout->addWidget(scholarshipMaxEdit, 2, 3);
    
    filterGridLayout->addWidget(dormitoryFilterCheck, 3, 0);
    filterGridLayout->addWidget(resetFiltersButton, 3, 1);
    
    searchLayout->addLayout(searchRowLayout);
    searchLayout->addLayout(filterGridLayout);
    
    mainLayout->addLayout(searchLayout);
    
    // Настройка таблицы
    tableView = new QTableView(this);
    model->setHorizontalHeaderLabels({"Фамилия", "Имя", "Отчество", "Группа", "Дата поступления", "Стипендия", "Общежитие"});
    tableView->setModel(model);
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->horizontalHeader()->setStretchLastSection(true);
    
    mainLayout->addWidget(tableView);
    
    // Настройка кнопок
    QHBoxLayout *mainButtonLayout = new QHBoxLayout();
    
    // Вертикальный layout для кнопок "Добавить" и "Удалить"
    QVBoxLayout *addDeleteLayout = new QVBoxLayout();
    
    addButton = new QPushButton("Добавить студента", this);
    deleteButton = new QPushButton("Удалить студента", this);
    
    addDeleteLayout->addWidget(addButton);
    addDeleteLayout->addWidget(deleteButton);
    
    mainButtonLayout->addLayout(addDeleteLayout);
    
    // Кнопки "Изменить стипендию" и "Обновить список" справа
    updateScholarshipButton = new QPushButton("Изменить стипендию", this);
    refreshButton = new QPushButton("Обновить список", this);
    
    mainButtonLayout->addWidget(updateScholarshipButton);
    mainButtonLayout->addWidget(refreshButton);
    
    // Добавляем растягивающий элемент для выравнивания кнопок
    QSpacerItem *horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);
    mainButtonLayout->addSpacerItem(horizontalSpacer);
    
    mainLayout->addLayout(mainButtonLayout);
    
    // Статус и прогресс
    statusLabelMain = new QLabel("Готово", this);
    progressBar = new QProgressBar(this);
    progressBar->setVisible(false);
    
    QHBoxLayout *statusLayout = new QHBoxLayout();
    statusLayout->addWidget(statusLabelMain);
    statusLayout->addWidget(progressBar);
    
    mainLayout->addLayout(statusLayout);
    
    // Подключение сигналов
    connect(searchButton, &QPushButton::clicked, this, &MainWindow::onFindStudent);
    connect(searchEdit, &QLineEdit::returnPressed, this, &MainWindow::onFindStudent);
    connect(groupFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFindStudent);
    connect(courseFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFindStudent);
    connect(yearFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFindStudent);
    // Убрали подключение сигнала для факультета, так как не передаем его в команду
    connect(scholarshipMinEdit, &QLineEdit::textChanged, this, &MainWindow::onFindStudent);
    connect(scholarshipMaxEdit, &QLineEdit::textChanged, this, &MainWindow::onFindStudent);
    connect(dormitoryFilterCheck, &QCheckBox::stateChanged, this, &MainWindow::onFindStudent);
    connect(resetFiltersButton, &QPushButton::clicked, this, &MainWindow::onResetFilters);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddStudent);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteStudent);
    connect(updateScholarshipButton, &QPushButton::clicked, this, &MainWindow::onUpdateScholarship);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::onRefreshList);
    
    // Подключение сигнала изменения выделения
    connect(tableView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::onSelectionChanged);
    
    // Изначально кнопки удаления и изменения стипендии отключены
    deleteButton->setEnabled(false);
    updateScholarshipButton->setEnabled(false);
}

void MainWindow::createMenus()
{
    // Меню "Отчеты"
    reportsMenu = menuBar()->addMenu("Отчеты");
    
    firstCourseDormAction = new QAction("Первокурсники в общежитии", this);
    connect(firstCourseDormAction, &QAction::triggered, [this]() {
        DormitoryDialog dialog(connection, this);
        dialog.exec();
    });
    reportsMenu->addAction(firstCourseDormAction);
    
    studentGroupViewAction = new QAction("ФИО и группы", this);
    connect(studentGroupViewAction, &QAction::triggered, [this]() {
        GroupViewDialog dialog(connection, this);
        dialog.exec();
    });
    reportsMenu->addAction(studentGroupViewAction);
    
    customReportAction = new QAction("Настраиваемый отчет", this);
    connect(customReportAction, &QAction::triggered, [this]() {
        CustomReportDialog dialog(connection, this);
        dialog.exec();
    });
    reportsMenu->addAction(customReportAction);
    
    // Меню "Сервис"
    serviceMenu = menuBar()->addMenu("Сервис");
    
    // Добавляем действия для авторизации
    loginAction = new QAction("Вход", this);
    connect(loginAction, &QAction::triggered, this, &MainWindow::onLogin);
    serviceMenu->addAction(loginAction);
    
    logoutAction = new QAction("Выход из системы", this);
    logoutAction->setEnabled(false); // По умолчанию отключено
    connect(logoutAction, &QAction::triggered, this, &MainWindow::onLogout);
    serviceMenu->addAction(logoutAction);
    
    serviceMenu->addSeparator(); // Разделитель
    
    userManagementAction = new QAction("Управление пользователями", this);
    userManagementAction->setEnabled(false); // По умолчанию отключено
    connect(userManagementAction, &QAction::triggered, [this]() {
        UserManagementDialog dialog(connection, this);
        dialog.exec();
    });
    serviceMenu->addAction(userManagementAction);
    
    viewLogsAction = new QAction("Просмотр логов", this);
    viewLogsAction->setEnabled(false); // По умолчанию отключено
    connect(viewLogsAction, &QAction::triggered, [this]() {
        LogViewDialog dialog(connection, this);
        dialog.exec();
    });
    serviceMenu->addAction(viewLogsAction);
    
    serviceMenu->addSeparator(); // Разделитель
    
    settingsAction = new QAction("Настройки", this);
    connect(settingsAction, &QAction::triggered, [this]() {
        QMessageBox::information(this, "Настройки", "Функция в разработке");
    });
    serviceMenu->addAction(settingsAction);
    
    refreshAction = new QAction("Обновить данные", this);
    connect(refreshAction, &QAction::triggered, this, &MainWindow::onRefreshData);
    serviceMenu->addAction(refreshAction);
    
    exitAction = new QAction("Выход", this);
    connect(exitAction, &QAction::triggered, qApp, &QApplication::quit);
    serviceMenu->addAction(exitAction);
    
    // Обновляем UI авторизации
    updateAuthUI();
}


void MainWindow::loadStudents()
{
    // Показываем индикатор загрузки
    progressBar->setVisible(true);
    progressBar->setRange(0, 0); // Индикатор прогресса в режиме ожидания
    statusLabelMain->setText("Загрузка данных...");
    
    QJsonObject response = connection->sendCommand("GET_ALL");
    
    // Скрываем индикатор загрузки
    progressBar->setVisible(false);
    progressBar->setRange(0, 100);
    
    if (response["status"].toString() == "success") {
        QJsonArray students = response["data"].toArray();
        populateTable(students);
        statusLabelMain->setText(QString("Загружено студентов: %1").arg(students.size()));
        
        // Временно отключаем сигналы фильтров, чтобы избежать лишних запросов
        disconnect(groupFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFindStudent);
        disconnect(courseFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFindStudent);
        disconnect(yearFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFindStudent);
        disconnect(scholarshipMinEdit, &QLineEdit::textChanged, this, &MainWindow::onFindStudent);
        disconnect(scholarshipMaxEdit, &QLineEdit::textChanged, this, &MainWindow::onFindStudent);
        disconnect(dormitoryFilterCheck, &QCheckBox::stateChanged, this, &MainWindow::onFindStudent);
        
        // Заполняем списки групп, учебных лет и факультетов
        if (groupFilterCombo) {
            // Сохраняем текущий выбор
            QString currentGroup = groupFilterCombo->currentText();
            
            // Очищаем список и добавляем "Все"
            groupFilterCombo->clear();
            groupFilterCombo->addItem("Все", "");
            
            // Очищаем и заполняем список учебных лет
            yearFilterCombo->clear();
            yearFilterCombo->addItem("Все", "");
            
            // Собираем уникальные группы, учебные годы и факультеты
            QSet<QString> groups;
            QSet<QString> faculties;
            QSet<QString> academicYears;
            
            for (const auto &studentValue : students) {
                QJsonObject student = studentValue.toObject();
                QString group = student["group_number"].toString();
                QString faculty = student["faculty"].toString();
                QString admissionDate = student["admission_date"].toString();
                
                if (!group.isEmpty()) {
                    groups.insert(group);
                }
                
                if (!faculty.isEmpty()) {
                    faculties.insert(faculty);
                }
                
                // Извлекаем учебный год из даты поступления
                if (!admissionDate.isEmpty()) {
                    QDate date = QDate::fromString(admissionDate, "yyyy-MM-dd");
                    if (date.isValid()) {
                        int year = date.year();
                        QString academicYear = QString("%1-%2").arg(year).arg(year + 1);
                        academicYears.insert(academicYear);
                    }
                }
            }
            
            // Сортируем и добавляем учебные годы в комбобокс
            QStringList sortedYears = academicYears.values();
            std::sort(sortedYears.begin(), sortedYears.end());
            for (const QString &year : sortedYears) {
                yearFilterCombo->addItem(year, year);
            }
            
            // Сортируем и добавляем группы в комбобокс
            QStringList sortedGroups = groups.values();
            std::sort(sortedGroups.begin(), sortedGroups.end());
            for (const QString &group : sortedGroups) {
                groupFilterCombo->addItem(group, group);
            }
            
            // Восстанавливаем предыдущий выбор, если он был
            int index = groupFilterCombo->findText(currentGroup);
            if (index >= 0) {
                groupFilterCombo->setCurrentIndex(index);
            }
        }
        
        // Восстанавливаем сигналы фильтров
        connect(groupFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFindStudent);
        connect(courseFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFindStudent);
        connect(yearFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFindStudent);
        connect(scholarshipMinEdit, &QLineEdit::textChanged, this, &MainWindow::onFindStudent);
        connect(scholarshipMaxEdit, &QLineEdit::textChanged, this, &MainWindow::onFindStudent);
        connect(dormitoryFilterCheck, &QCheckBox::stateChanged, this, &MainWindow::onFindStudent);
    } else {
        statusLabelMain->setText("Ошибка загрузки данных");
        // Не показываем QMessageBox, так как это может быть раздражающим при кратковременных ошибках
    }
}

void MainWindow::populateTable(const QJsonArray &students)
{
    // Очищаем модель
    model->setRowCount(0);
    
    for (const auto &studentValue : students) {
        QJsonObject studentJson = studentValue.toObject();
        StudentData student = StudentData::fromJsonObject(studentJson);
        
        QList<QStandardItem*> row;
        
        // Фамилия
        QStandardItem *lastNameItem = new QStandardItem(student.lastName);
        lastNameItem->setEditable(false);
        row.append(lastNameItem);
        
        // Имя
        QStandardItem *firstNameItem = new QStandardItem(student.firstName);
        firstNameItem->setEditable(false);
        row.append(firstNameItem);
        
        // Отчество
        QStandardItem *patronymicItem = new QStandardItem(student.patronymic);
        patronymicItem->setEditable(false);
        row.append(patronymicItem);
        
        // Группа
        QStandardItem *groupItem = new QStandardItem(student.groupNumber);
        groupItem->setEditable(false);
        row.append(groupItem);
        
        // Дата поступления
        QStandardItem *admissionDateItem = new QStandardItem(student.admissionDate);
        admissionDateItem->setEditable(false);
        row.append(admissionDateItem);
        
        // Стипендия
        QStandardItem *scholarshipItem = new QStandardItem(QString::number(student.scholarshipAmount, 'f', 2));
        scholarshipItem->setEditable(false);
        row.append(scholarshipItem);
        
        // Общежитие
        QStandardItem *dormItem = new QStandardItem(student.needsDormitory ? "Да" : "Нет");
        dormItem->setEditable(false);
        row.append(dormItem);
        
        model->appendRow(row);
    }
    
    // Устанавливаем ширину колонок
    tableView->setColumnWidth(0, 120);  // Фамилия
    tableView->setColumnWidth(1, 100);  // Имя
    tableView->setColumnWidth(2, 100);  // Отчество
    tableView->setColumnWidth(3, 80);   // Группа
    tableView->setColumnWidth(4, 120);  // Дата поступления
    tableView->setColumnWidth(5, 100);  // Стипендия
    tableView->setColumnWidth(6, 80);   // Общежитие
}

void MainWindow::onAddStudent()
{
    AddStudentDialog dialog(connection, this);
    if (dialog.exec() == QDialog::Accepted) {
        // После успешного добавления обновляем список
        loadStudents();
    }
}

void MainWindow::onDeleteStudent()
{
    // Получаем выделенную строку
    QModelIndexList selection = tableView->selectionModel()->selectedRows();
    if (selection.isEmpty()) {
        QMessageBox::information(this, "Информация", "Выберите студента для удаления");
        return;
    }
    
    // Получаем индекс в модели
    QModelIndex index = selection.first();
    QString lastName = model->item(index.row(), 0)->text(); // Фамилия
    QString firstName = model->item(index.row(), 1)->text(); // Имя
    QString patronymic = model->item(index.row(), 2)->text(); // Отчество
    QString group = model->item(index.row(), 3)->text();    // Группа
    
    // Создаем полное имя для отображения в диалоге
    QString fullName = QString("%1 %2 %3").arg(lastName, firstName, patronymic).trimmed();
    
    DeleteStudentDialog dialog(connection, fullName, group, this);
    if (dialog.exec() == QDialog::Accepted) {
        // После успешного удаления обновляем список
        loadStudents();
    }
}

void MainWindow::onUpdateScholarship()
{
    // Получаем выделенную строку
    QModelIndexList selection = tableView->selectionModel()->selectedRows();
    if (selection.isEmpty()) {
        QMessageBox::information(this, "Информация", "Выберите студента для изменения стипендии");
        return;
    }
    
    // Получаем индекс в модели
    QModelIndex index = selection.first();
    QString lastName = model->item(index.row(), 0)->text(); // Фамилия
    QString firstName = model->item(index.row(), 1)->text(); // Имя
    QString patronymic = model->item(index.row(), 2)->text(); // Отчество
    QString group = model->item(index.row(), 3)->text();    // Группа
    double currentScholarship = model->item(index.row(), 5)->text().toDouble(); // Стипендия
    
    // Формируем полное имя
    QString fullName = QString("%1 %2 %3").arg(lastName, firstName, patronymic).trimmed();
    
    UpdateScholarshipDialog dialog(connection, fullName, group, currentScholarship, this);
    if (dialog.exec() == QDialog::Accepted) {
        // После успешного изменения обновляем список
        loadStudents();
    }
}

void MainWindow::onRefreshList()
{
    loadStudents();
}

void MainWindow::onFindStudent()
{
    // Показываем индикатор загрузки
    progressBar->setVisible(true);
    progressBar->setRange(0, 0);
    statusLabelMain->setText("Поиск данных...");
    
    // Получаем значения фильтров
    QString searchName = searchEdit->text().trimmed();
    QString selectedGroup = groupFilterCombo->currentData().toString();
    QString selectedCourse = courseFilterCombo->currentData().toString();
    QString academicYearFilter = yearFilterCombo->currentText().trimmed();
    if (yearFilterCombo->currentIndex() == 0) { // Если выбран "Все"
        academicYearFilter = "";
    }
    // QString facultyFilter = facultyFilterEdit->text().trimmed(); // Убрали факультет из команды
    
    QString minScholarshipStr = scholarshipMinEdit->text().trimmed();
    QString maxScholarshipStr = scholarshipMaxEdit->text().trimmed();
    bool hasMinScholarship = !minScholarshipStr.isEmpty();
    bool hasMaxScholarship = !maxScholarshipStr.isEmpty();
    double minScholarship = hasMinScholarship ? minScholarshipStr.toDouble() : 0;
    double maxScholarship = hasMaxScholarship ? maxScholarshipStr.toDouble() : std::numeric_limits<double>::max();
    
    // Проверяем состояние чекбокса общежития
    Qt::CheckState dormitoryState = dormitoryFilterCheck->checkState();
    int needsDormitoryFilter = -1; // -1: все, 0: нет, 1: да
    if (dormitoryState != Qt::PartiallyChecked) {
        needsDormitoryFilter = (dormitoryState == Qt::Checked) ? 1 : 0;
    }
    
    // Формируем команду для сервера с фильтрами
    QString command = QString("GET_FILTERED_STUDENTS|%1|%2|%3|%4|%5|%6|%7")
                      .arg(searchName)
                      .arg(selectedGroup)
                      .arg(selectedCourse)
                      .arg(QString::number(minScholarship))
                      .arg(QString::number(maxScholarship))
                      .arg(QString::number(needsDormitoryFilter))
                      .arg(academicYearFilter);
    
    QJsonObject response = connection->sendCommand(command);
    
    // Скрываем индикатор загрузки
    progressBar->setVisible(false);
    progressBar->setRange(0, 100);
    
    if (response["status"].toString() == "success") {
        QJsonArray filteredStudents = response["data"].toArray();
        populateTable(filteredStudents);
        statusLabelMain->setText(QString("Найдено студентов: %1").arg(filteredStudents.size()));
    } else {
        statusLabelMain->setText("Ошибка поиска: " + response["message"].toString());
        QMessageBox::warning(this, "Ошибка", "Не удалось выполнить поиск: " + response["message"].toString());
    }
}

void MainWindow::onSelectionChanged()
{
    QModelIndexList selection = tableView->selectionModel()->selectedRows();
    bool hasSelection = !selection.isEmpty();
    
    deleteButton->setEnabled(hasSelection);
    updateScholarshipButton->setEnabled(hasSelection);
}

void MainWindow::onResetFilters()
{
    // Сбрасываем все фильтры к значениям по умолчанию
    searchEdit->setText("");
    groupFilterCombo->setCurrentIndex(0); // "Все"
    courseFilterCombo->setCurrentIndex(0); // "Все"
    yearFilterCombo->setCurrentIndex(0); // "Все"
    facultyFilterEdit->setText(""); // Сброс факультета
    scholarshipMinEdit->setText("");
    scholarshipMaxEdit->setText("");
    dormitoryFilterCheck->setCheckState(Qt::PartiallyChecked); // "Все"
    
    // Обновляем таблицу, чтобы показать всех студентов
    loadStudents();
}

void MainWindow::onRefreshData()
{
    // Отправляем команду GET_ALL для обновления данных
    QJsonObject response = connection->sendCommand("GET_ALL");
    
    if (response["status"].toString() == "success") {
        QJsonArray students = response["data"].toArray();
        statusLabelMain->setText(QString("Данные успешно обновлены. Загружено студентов: %1").arg(students.size()));
        loadStudents(); // Обновляем список студентов
    } else {
        statusLabelMain->setText("Ошибка обновления данных: " + response["message"].toString());
        QMessageBox::warning(this, "Ошибка", "Не удалось обновить данные: " + response["message"].toString());
    }
}
void MainWindow::updateAuthUI()
{
    bool isAuthenticated = connection->isAuthenticated();
    
    loginAction->setEnabled(!isAuthenticated);
    logoutAction->setEnabled(isAuthenticated);
    
    // Получаем роль текущего пользователя из Connection
    bool isAdmin = false; // По умолчанию считаем, что пользователь - оператор
    
    if (isAuthenticated) {
        QString userRole = connection->getUserRole();
        isAdmin = (userRole == "admin");
    }
    
    // Управление пользователями и просмотр логов доступны только администратору
    userManagementAction->setEnabled(isAuthenticated && isAdmin);
    viewLogsAction->setEnabled(isAuthenticated && isAdmin);
    
    // Обновляем заголовок окна
    if (isAuthenticated) {
        QString userRole = isAdmin ? "Администратор" : "Оператор";
        setWindowTitle("Управление личными карточками студентов - Пользователь: " + userRole);
    } else {
        setWindowTitle("Управление личными карточками студентов");
    }
}

void MainWindow::onLogin()
{
    LoginDialog dialog(connection, this);
    if (dialog.exec() == QDialog::Accepted) {
        // Обновляем UI авторизации для отражения роли пользователя
        updateAuthUI();
        // Получаем роль из LoginDialog и устанавливаем её в Connection
        QString userRole = dialog.getRole();
        connection->setUserRole(userRole);
        statusLabelMain->setText("Успешный вход как " + userRole);
    }
}


void MainWindow::onLogout()
{
    QJsonObject response = connection->logout(connection->getSessionToken());
    
    if (response["status"].toString() == "success") {
        statusLabelMain->setText("Выход из системы выполнен");
    } else {
        statusLabelMain->setText("Ошибка при выходе из системы");
    }
    
    updateAuthUI();
}
