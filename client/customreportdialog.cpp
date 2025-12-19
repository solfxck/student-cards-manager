#include "customreportdialog.h"
#include <QFileDialog>
#include <QTextStream>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFileInfo>

CustomReportDialog::CustomReportDialog(Connection *conn, QWidget *parent)
    : QDialog(parent)
    , connection(conn)
{
    setupUI();
    // Загружаем данные для фильтров после полной инициализации интерфейса
    loadFiltersData();
}

void CustomReportDialog::setupUI()
{
    setWindowTitle("Настраиваемый отчет по студентам");
    setModal(false);
    resize(900, 600);
    
    mainLayout = new QVBoxLayout(this);
    
    // Группа фильтров
    filtersGroupBox = new QGroupBox("Фильтры", this);
    filtersLayout = new QGridLayout(filtersGroupBox);
    
    // Фильтр по имени
    nameFilterLabel = new QLabel("ФИО студента:", this);
    nameFilterEdit = new QLineEdit(this);
    filtersLayout->addWidget(nameFilterLabel, 0, 0);
    filtersLayout->addWidget(nameFilterEdit, 0, 1);
    
    // Фильтр по курсу
    courseFilterLabel = new QLabel("Курс:", this);
    courseFilterSpinBox = new QSpinBox(this);
    courseFilterSpinBox->setRange(1, 6);
    courseFilterSpinBox->setValue(0);
    courseFilterSpinBox->setSpecialValueText("Все");
    filtersLayout->addWidget(courseFilterLabel, 0, 2);
    filtersLayout->addWidget(courseFilterSpinBox, 0, 3);
    
    // Фильтр по группе
    groupFilterLabel = new QLabel("Группа:", this);
    groupFilterCombo = new QComboBox(this);
    groupFilterCombo->addItem("Все", "");
    filtersLayout->addWidget(groupFilterLabel, 1, 0);
    filtersLayout->addWidget(groupFilterCombo, 1, 1);
    
    // Фильтр по стипендии (мин)
    scholarshipMinLabel = new QLabel("Стипендия от:", this);
    scholarshipMinSpinBox = new QDoubleSpinBox(this);
    scholarshipMinSpinBox->setRange(0, 100000);
    scholarshipMinSpinBox->setValue(0);
    scholarshipMinSpinBox->setSuffix(" руб.");
    filtersLayout->addWidget(scholarshipMinLabel, 1, 2);
    filtersLayout->addWidget(scholarshipMinSpinBox, 1, 3);
    
    // Фильтр по стипендии (макс)
    scholarshipMaxLabel = new QLabel("Стипендия до:", this);
    scholarshipMaxSpinBox = new QDoubleSpinBox(this);
    scholarshipMaxSpinBox->setRange(0, 100000);
    scholarshipMaxSpinBox->setValue(1000);
    scholarshipMaxSpinBox->setSuffix(" руб.");
    filtersLayout->addWidget(scholarshipMaxLabel, 2, 0);
    filtersLayout->addWidget(scholarshipMaxSpinBox, 2, 1);
    
    // Фильтр по общежитию
    dormitoryFilterCheckBox = new QCheckBox("Нуждается в общежитии", this);
    dormitoryFilterCheckBox->setTristate(true);
    dormitoryFilterCheckBox->setCheckState(Qt::PartiallyChecked); // "Все" как частично отмеченное
    filtersLayout->addWidget(dormitoryFilterCheckBox, 2, 2, 1, 2);
    
    // Фильтр по учебному году
    academicYearFilterLabel = new QLabel("Учебный год:", this);
    academicYearFilterCombo = new QComboBox(this);
    academicYearFilterCombo->addItem("Все", "");
    academicYearFilterCombo->setEditable(true); // Позволяем вводить свои значения
    filtersLayout->addWidget(academicYearFilterLabel, 3, 0);
    filtersLayout->addWidget(academicYearFilterCombo, 3, 1);
    
    // Кнопка генерации отчета
    generateButton = new QPushButton("Сгенерировать отчет", this);
    connect(generateButton, &QPushButton::clicked, this, &CustomReportDialog::onGenerateReportClicked);
    filtersLayout->addWidget(generateButton, 3, 2, 1, 2);
    
    // Кнопка генерации отчета
    generateButton = new QPushButton("Сгенерировать отчет", this);
    connect(generateButton, &QPushButton::clicked, this, &CustomReportDialog::onGenerateReportClicked);
    filtersLayout->addWidget(generateButton, 3, 0, 1, 4);
    
    mainLayout->addWidget(filtersGroupBox);
    
    // Таблица с результатами
    tableView = new QTableWidget(this);
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->horizontalHeader()->setStretchLastSection(true);
    tableView->setColumnCount(5);
    tableView->setHorizontalHeaderLabels({"ФИО", "Курс", "Группа", "Стипендия", "Общежитие"});
    
    mainLayout->addWidget(tableView);
    
    // Кнопки управления
    buttonLayout = new QHBoxLayout();
    
    refreshButton = new QPushButton("Обновить", this);
    connect(refreshButton, &QPushButton::clicked, this, &CustomReportDialog::onRefreshClicked);
    buttonLayout->addWidget(refreshButton);
    
    saveButton = new QPushButton("Сохранить отчет", this);
    connect(saveButton, &QPushButton::clicked, this, &CustomReportDialog::onSaveReportClicked);
    buttonLayout->addWidget(saveButton);
    
    buttonLayout->addStretch();
    
    mainLayout->addLayout(buttonLayout);
    
    // Статистика
    statsLabel = new QLabel(this);
    statsLabel->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(statsLabel);
    
    // Статус и прогресс
    statusLabel = new QLabel("Готово", this);
    progressBar = new QProgressBar(this);
    progressBar->setVisible(false);
    
    QHBoxLayout *statusLayout = new QHBoxLayout();
    statusLayout->addWidget(statusLabel);
    statusLayout->addWidget(progressBar);
    
    mainLayout->addLayout(statusLayout);
}
void CustomReportDialog::loadFiltersData()
{
    // Показываем индикатор загрузки
    if (progressBar) {
        progressBar->setVisible(true);
        progressBar->setRange(0, 0);
    }
    if (statusLabel) {
        statusLabel->setText("Загрузка данных для фильтров...");
    }
    
    // Загружаем все студенты для заполнения фильтров
    QJsonObject response = connection->sendCommand("GET_ALL");
    
    // Скрываем индикатор загрузки
    if (progressBar) {
        progressBar->setVisible(false);
        progressBar->setRange(0, 100);
    }
    if (statusLabel) {
        statusLabel->setText("Готово");
    }
    
    if (response["status"].toString() == "success") {
        QJsonArray students = response["data"].toArray();
        
        // Заполняем список групп
        if (groupFilterCombo) {
            // Сохраняем текущий выбор
            QString currentGroup = groupFilterCombo->currentText();
            
            // Очищаем список и добавляем "Все"
            groupFilterCombo->clear();
            groupFilterCombo->addItem("Все", "");
            
            // Очищаем и заполняем список учебных лет
            if (academicYearFilterCombo) {
                academicYearFilterCombo->clear();
                academicYearFilterCombo->addItem("Все", "");
            }
            
            // Собираем уникальные группы и учебные годы
            QSet<QString> groups;
            QSet<QString> academicYears;
            
            for (const auto &studentValue : students) {
                QJsonObject student = studentValue.toObject();
                QString group = student["group_number"].toString();
                QString admissionDate = student["admission_date"].toString();
                
                if (!group.isEmpty()) {
                    groups.insert(group);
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
            if (academicYearFilterCombo) {
                QStringList sortedYears = academicYears.values();
                std::sort(sortedYears.begin(), sortedYears.end());
                for (const QString &year : sortedYears) {
                    academicYearFilterCombo->addItem(year, year);
                }
            }
            
            // Сортируем и добавляем группы в комбобокс
            QStringList sortedGroups = groups.values();
            std::sort(sortedGroups.begin(), sortedGroups.end());
            for (const QString &group : sortedGroups) {
                groupFilterCombo->addItem(group, group);
            }
            
            // Восстанавливаем предыдущий выбор, если он был и группа все еще существует
            if (!currentGroup.isEmpty() && currentGroup != "Все") {
                int index = groupFilterCombo->findText(currentGroup);
                if (index >= 0) {
                    groupFilterCombo->setCurrentIndex(index);
                } else {
                    groupFilterCombo->setCurrentIndex(0); // Выбираем "Все" по умолчанию
                }
            } else {
                groupFilterCombo->setCurrentIndex(0); // Выбираем "Все" по умолчанию
            }
        }
    } else {
        // Оставляем базовые значения, если загрузка не удалась
        if (groupFilterCombo) {
            groupFilterCombo->clear();
            groupFilterCombo->addItem("Все", "");
        }
        if (academicYearFilterCombo) {
            academicYearFilterCombo->clear();
            academicYearFilterCombo->addItem("Все", "");
        }
    }
}

void CustomReportDialog::onGenerateReportClicked()
{
    // Показываем индикатор загрузки
    progressBar->setVisible(true);
    progressBar->setRange(0, 0);
    statusLabel->setText("Генерация отчета...");
    
    // Подготавливаем параметры фильтрации
    QJsonObject params;
    
    if (!nameFilterEdit->text().isEmpty()) {
        params["full_name"] = nameFilterEdit->text();
    }
    
    if (courseFilterSpinBox->value() > 0) {
        params["course"] = courseFilterSpinBox->value();
    }
    
    QString selectedGroup = groupFilterCombo->currentData().toString();
    if (!selectedGroup.isEmpty()) {
        params["group_number"] = selectedGroup;
    }
    
    if (scholarshipMinSpinBox->value() > 0) {
        params["scholarship_min"] = scholarshipMinSpinBox->value();
    }
    
    if (scholarshipMaxSpinBox->value() < 100000) {
        params["scholarship_max"] = scholarshipMaxSpinBox->value();
    }
    
    // Проверяем состояние чекбокса общежития
    Qt::CheckState dormitoryState = dormitoryFilterCheckBox->checkState();
    if (dormitoryState != Qt::PartiallyChecked) {
        params["dormitory_needed"] = (dormitoryState == Qt::Checked);
    }
    
    // Фильтр по учебному году
    QString academicYearFilter = academicYearFilterCombo->currentText().trimmed();
    if (academicYearFilterCombo->currentIndex() != 0) { // Если выбран не "Все"
        params["academic_year"] = academicYearFilter;
    }
    
    // Отправляем команду на сервер
    QJsonObject request;
    request["command"] = "GET_CUSTOM_STUDENT_REPORT";
    request["params"] = params;
    
    QJsonDocument doc(request);
    QString requestStr = doc.toJson(QJsonDocument::Compact);
    
    QJsonObject response = connection->sendCommand(requestStr);
    
    // Скрываем индикатор загрузки
    progressBar->setVisible(false);
    progressBar->setRange(0, 100);
    
    if (response["status"].toString() == "success") {
        QJsonArray students = response["data"].toArray();
        currentData = students;  // Сохраняем данные для сохранения
        populateTable(students);
        updateStatistics(students);
        statusLabel->setText(QString("Сгенерировано %1 записей").arg(students.size()));
    } else {
        statusLabel->setText("Ошибка генерации отчета");
        QMessageBox::warning(this, "Ошибка", "Не удалось сгенерировать отчет: " + response["message"].toString());
    }
}

void CustomReportDialog::populateTable(const QJsonArray &students)
{
    tableView->setRowCount(0);
    
    for (const auto &studentValue : students) {
        QJsonObject student = studentValue.toObject();
        
        int row = tableView->rowCount();
        tableView->insertRow(row);
        
        // ФИО
        QTableWidgetItem *nameItem = new QTableWidgetItem(student["full_name"].toString());
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
        tableView->setItem(row, 0, nameItem);
        
        // Курс
        QTableWidgetItem *courseItem = new QTableWidgetItem(QString::number(student["current_course"].toInt()));
        courseItem->setFlags(courseItem->flags() & ~Qt::ItemIsEditable);
        tableView->setItem(row, 1, courseItem);
        
        // Группа
        QTableWidgetItem *groupItem = new QTableWidgetItem(student["group_number"].toString());
        groupItem->setFlags(groupItem->flags() & ~Qt::ItemIsEditable);
        tableView->setItem(row, 2, groupItem);
        
        // Дата поступления
        QTableWidgetItem *admissionDateItem = new QTableWidgetItem(student["admission_date"].toString());
        admissionDateItem->setFlags(admissionDateItem->flags() & ~Qt::ItemIsEditable);
        tableView->setItem(row, 3, admissionDateItem);
        
        // Стипендия
        QTableWidgetItem *scholarshipItem = new QTableWidgetItem(QString::number(student["scholarship_amount"].toDouble(), 'f', 2));
        scholarshipItem->setFlags(scholarshipItem->flags() & ~Qt::ItemIsEditable);
        tableView->setItem(row, 4, scholarshipItem);
        
        // Общежитие
        QTableWidgetItem *dormitoryItem = new QTableWidgetItem(student["needs_dormitory"].toBool() ? "Да" : "Нет");
        dormitoryItem->setFlags(dormitoryItem->flags() & ~Qt::ItemIsEditable);
        tableView->setItem(row, 5, dormitoryItem);
    }
    
    // Устанавливаем ширину колонок
    tableView->setColumnCount(6);  // Увеличиваем количество колонок
    tableView->setHorizontalHeaderLabels({"ФИО", "Курс", "Группа", "Дата поступления", "Стипендия", "Общежитие"});
    tableView->setColumnWidth(0, 150);  // ФИО
    tableView->setColumnWidth(1, 60);   // Курс
    tableView->setColumnWidth(2, 80);   // Группа
    tableView->setColumnWidth(3, 120);  // Дата поступления
    tableView->setColumnWidth(4, 100);  // Стипендия
    tableView->setColumnWidth(5, 100);  // Общежитие
}

void CustomReportDialog::updateStatistics(const QJsonArray &students)
{
    int count = students.size();
    double totalScholarship = 0.0;
    int dormitoryNeededCount = 0;
    
    for (const auto &studentValue : students) {
        QJsonObject student = studentValue.toObject();
        totalScholarship += student["scholarship_amount"].toDouble();
        if (student["needs_dormitory"].toBool()) {
            dormitoryNeededCount++;
        }
    }
    
    double averageScholarship = count > 0 ? totalScholarship / count : 0.0;
    
    QString statsText = QString("Всего студентов: %1, Средняя стипендия: %2 руб., Нуждаются в общежитии: %3")
                        .arg(count)
                        .arg(averageScholarship, 0, 'f', 2)
                        .arg(dormitoryNeededCount);
    
    statsLabel->setText(statsText);
}

void CustomReportDialog::onRefreshClicked()
{
    onGenerateReportClicked();
}

void CustomReportDialog::onSaveReportClicked()
{
    if (currentData.isEmpty()) {
        QMessageBox::information(this, "Информация", "Нет данных для сохранения");
        return;
    }
    
    // Открываем диалог сохранения
    QFileDialog dialog(this, "Сохранить отчет", "custom_report", "CSV файлы (*.csv);;Текстовые файлы (*.txt);;Все файлы (*)");
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    
    if (dialog.exec() == QDialog::Accepted) {
        QStringList selectedFiles = dialog.selectedFiles();
        if (selectedFiles.isEmpty()) {
            return; // Отмена сохранения
        }
        
        QString fileName = selectedFiles.first();
        
        // Проверяем, было ли выбрано расширение в диалоге
        QString selectedFilter = dialog.selectedNameFilter();
        QFileInfo fileInfo(fileName);
        if (fileInfo.suffix().isEmpty()) {
            // Если пользователь не указал расширение, добавляем его в зависимости от выбранного фильтра
            if (selectedFilter.contains("CSV файлы", Qt::CaseInsensitive)) {
                fileName += ".csv";
            } else if (selectedFilter.contains("Текстовые файлы", Qt::CaseInsensitive)) {
                fileName += ".txt";
            } else {
                fileName += ".csv"; // по умолчанию CSV
            }
        }
        
        QFile file(fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для записи");
            return;
        }
        
        QTextStream out(&file);
        out.setCodec("UTF-8"); // Устанавливаем кодировку UTF-8
        
        // Определяем формат файла
        QString fileExtension = QFileInfo(fileName).suffix().toLower();
        
        if (fileExtension == "csv") {
            // Формат CSV - только данные без заголовков отчета для импорта
            out << QString("\"ФИО\",\"Курс\",\"Группа\",\"Дата поступления\",\"Стипендия\",\"Общежитие\"\n");
            
            for (const auto &studentValue : currentData) {
                QJsonObject student = studentValue.toObject();
                
                QString fullName = student["full_name"].toString().replace("\"", "\"\"");
                QString course = QString::number(student["current_course"].toInt());
                QString group = student["group_number"].toString().replace("\"", "\"\"");
                QString admissionDate = student["admission_date"].toString().replace("\"", "\"\"");
                QString scholarship = QString::number(student["scholarship_amount"].toDouble(), 'f', 2);
                QString dormitory = student["needs_dormitory"].toBool() ? "Да" : "Нет";
                
                out << QString("\"%1\",\"%2\",\"%3\",\"%4\",\"%5\",\"%6\"\n")
                       .arg(fullName)
                       .arg(course)
                       .arg(group)
                       .arg(admissionDate)
                       .arg(scholarship)
                       .arg(dormitory);
            }
        } else {
            // Формат TXT (по умолчанию) - человекочитаемый формат с заголовками и информацией о фильтрах
            // Заголовок отчета
            out << "Настраиваемый отчет по студентам\n";
            out << "==================================\n\n";
            
            // Добавляем информацию о примененных фильтрах
            out << "Примененные фильтры:\n";
            if (!nameFilterEdit->text().isEmpty()) {
                out << QString(" ФИО: %1\n").arg(nameFilterEdit->text());
            }
            if (courseFilterSpinBox->value() > 0) {
                out << QString(" Курс: %1\n").arg(courseFilterSpinBox->value());
            }
            if (groupFilterCombo->currentIndex() > 0) {
                out << QString(" Группа: %1\n").arg(groupFilterCombo->currentText());
            }
            if (scholarshipMinSpinBox->value() > 0) {
                out << QString("  Стипендия от: %1 руб.\n").arg(scholarshipMinSpinBox->value());
            }
            if (scholarshipMaxSpinBox->value() < 100000) {
                out << QString(" Стипендия до: %1 руб.\n").arg(scholarshipMaxSpinBox->value());
            }
            Qt::CheckState dormitoryState = dormitoryFilterCheckBox->checkState();
            if (dormitoryState != Qt::PartiallyChecked) {
                out << QString(" Нуждаются в общежитии: %1\n").arg(dormitoryState == Qt::Checked ? "Да" : "Нет");
            }
            if (academicYearFilterCombo->currentIndex() > 0) {
                out << QString(" Учебный год: %1\n").arg(academicYearFilterCombo->currentText());
            }
            out << "\n";
            
            // Таблица с данными
            out << QString("%1\t%2\t%3\t%4\t%5\t%6\n")
                   .arg("ФИО", -30)
                   .arg("Курс", -5)
                   .arg("Группа", -10)
                   .arg("Дата поступления", -15)
                   .arg("Стипендия", -10)
                   .arg("Общежитие", -10);
            out << QString("----------------------------------------\n");
            
            for (const auto &studentValue : currentData) {
                QJsonObject student = studentValue.toObject();
                
                QString fullName = student["full_name"].toString();
                QString course = QString::number(student["current_course"].toInt());
                QString group = student["group_number"].toString();
                QString admissionDate = student["admission_date"].toString();
                QString scholarship = QString::number(student["scholarship_amount"].toDouble(), 'f', 2);
                QString dormitory = student["needs_dormitory"].toBool() ? "Да" : "Нет";
                
                out << QString("%1\t%2\t%3\t%4\t%5\t%6\n")
                       .arg(fullName, -30)
                       .arg(course, -5)
                       .arg(group, -10)
                       .arg(admissionDate, -15)
                       .arg(scholarship, -10)
                       .arg(dormitory, -10);
            }
            
            // Статистика (только для TXT формата)
            out << QString("\nСтатистика:\n");
            out << QString("Всего студентов: %1\n").arg(currentData.size());
            
            double totalScholarship = 0.0;
            int dormitoryNeededCount = 0;
            
            for (const auto &studentValue : currentData) {
                QJsonObject student = studentValue.toObject();
                totalScholarship += student["scholarship_amount"].toDouble();
                if (student["needs_dormitory"].toBool()) {
                    dormitoryNeededCount++;
                }
            }
            
            double averageScholarship = currentData.size() > 0 ? totalScholarship / currentData.size() : 0.0;
            out << QString("Средняя стипендия: %1 руб.\n").arg(averageScholarship, 0, 'f', 2);
            out << QString("Нуждаются в общежитии: %1\n").arg(dormitoryNeededCount);
        }
        
        file.close();
        
        QMessageBox::information(this, "Успех", "Отчет успешно сохранен в файл: " + fileName);
    } else {
        return; // Отмена сохранения
    }
}