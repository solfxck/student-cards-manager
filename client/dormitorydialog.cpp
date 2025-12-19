#include "dormitorydialog.h"

DormitoryDialog::DormitoryDialog(Connection *conn, QWidget *parent)
    : QDialog(parent)
    , connection(conn)
    , model(new QStandardItemModel(this))
{
    setupUI();
    loadDormitoryStudents();
}

void DormitoryDialog::setupUI()
{
    setWindowTitle("Первокурсники, нуждающиеся в общежитии");
    setModal(false);
    resize(800, 600);
    
    mainLayout = new QVBoxLayout(this);
    
    // Настройка таблицы
    tableView = new QTableView(this);
    model->setHorizontalHeaderLabels({"ФИО", "Курс", "Группа", "Стипендия"});
    tableView->setModel(model);
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->horizontalHeader()->setStretchLastSection(true);
    
    mainLayout->addWidget(tableView);
    
    // Настройка кнопок
    buttonLayout = new QHBoxLayout();
    
    refreshButton = new QPushButton("Обновить", this);
    connect(refreshButton, &QPushButton::clicked, this, &DormitoryDialog::onRefreshClicked);
    buttonLayout->addWidget(refreshButton);
    
    saveButton = new QPushButton("Сохранить отчет", this);
    connect(saveButton, &QPushButton::clicked, this, &DormitoryDialog::onSaveReportClicked);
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

void DormitoryDialog::loadDormitoryStudents()
{
    // Показываем индикатор загрузки
    progressBar->setVisible(true);
    progressBar->setRange(0, 0); // Индикатор прогресса в режиме ожидания
    statusLabel->setText("Загрузка данных о первокурсниках в общежитии...");
    
    QJsonObject response = connection->sendCommand("GET_FIRSTCOURSE_DORM");
    
    // Скрываем индикатор загрузки
    progressBar->setVisible(false);
    progressBar->setRange(0, 100);
    
    if (response["status"].toString() == "success") {
        QJsonArray students = response["data"].toArray();
        populateTable(students);
        updateStatistics(students);
        statusLabel->setText(QString("Загружено %1 студентов").arg(students.size()));
    } else {
        statusLabel->setText("Ошибка загрузки данных");
        QMessageBox::warning(this, "Ошибка", "Не удалось загрузить список первокурсников в общежитии: " + response["message"].toString());
    }
}

void DormitoryDialog::populateTable(const QJsonArray &students)
{
    // Очищаем модель
    model->setRowCount(0);
    
    for (const auto &studentValue : students) {
        QJsonObject student = studentValue.toObject();
        
        QList<QStandardItem*> row;
        
        // ФИО
        QStandardItem *nameItem = new QStandardItem(student["full_name"].toString());
        nameItem->setEditable(false);
        row.append(nameItem);
        
        // Курс
        QStandardItem *courseItem = new QStandardItem(QString::number(student["course"].toInt()));
        courseItem->setEditable(false);
        row.append(courseItem);
        
        // Группа
        QStandardItem *groupItem = new QStandardItem(student["group_number"].toString());
        groupItem->setEditable(false);
        row.append(groupItem);
        
        // Стипендия
        QStandardItem *scholarshipItem = new QStandardItem(QString::number(student["scholarship_amount"].toDouble(), 'f', 2));
        scholarshipItem->setEditable(false);
        row.append(scholarshipItem);
        
        model->appendRow(row);
    }
    
    // Устанавливаем ширину колонок
    tableView->setColumnWidth(0, 250);  // ФИО
    tableView->setColumnWidth(1, 60);   // Курс
    tableView->setColumnWidth(2, 80);   // Группа
    tableView->setColumnWidth(3, 100);  // Стипендия
}

void DormitoryDialog::updateStatistics(const QJsonArray &students)
{
    int count = students.size();
    double totalScholarship = 0.0;
    
    for (const auto &studentValue : students) {
        QJsonObject student = studentValue.toObject();
        totalScholarship += student["scholarship_amount"].toDouble();
    }
    
    double averageScholarship = count > 0 ? totalScholarship / count : 0.0;
    
    QString statsText = QString("Всего первокурсников в общежитии: %1, Средняя стипендия: %2 руб.")
                        .arg(count)
                        .arg(averageScholarship, 0, 'f', 2);
    
    statsLabel->setText(statsText);
}

void DormitoryDialog::onRefreshClicked()
{
    loadDormitoryStudents();
}

void DormitoryDialog::onSaveReportClicked()
{
    if (model->rowCount() == 0) {
        QMessageBox::information(this, "Информация", "Нет данных для сохранения");
        return;
    }
    
    // Открываем диалог сохранения
    QFileDialog dialog(this, "Сохранить отчет", "firstcourse_dorm_report", "CSV файлы (*.csv);;Текстовые файлы (*.txt);;Все файлы (*)");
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
        
        QString fileExtension = QFileInfo(fileName).suffix().toLower();
        
        if (fileExtension == "csv") {
            // Формат CSV - только данные без заголовков отчета для импорта
            out << QString("\"ФИО\",\"Курс\",\"Группа\",\"Стипендия\",\"Общежитие\"\n");
            
            for (int row = 0; row < model->rowCount(); ++row) {
                QString fullName = model->item(row, 0)->text();
                QString course = model->item(row, 1)->text();
                QString group = model->item(row, 2)->text();
                QString scholarship = model->item(row, 3)->text();
                
                out << QString("\"%1\",\"%2\",\"%3\",\"%4\",\"%5\"\n")
                       .arg(fullName.replace("\"", "\"\""))  // Экранируем кавычки
                       .arg(course)
                       .arg(group)
                       .arg(scholarship)
                       .arg("Да");
            }
        } else {
            // Формат TXT (по умолчанию) - человекочитаемый формат с заголовками
            out << "Отчет о первокурсниках, нуждающихся в общежитии\n";
            out << "===============================================\n\n";
            
            // Данные студентов
            out << QString("%1\t%2\t%3\t%4\t%5\n")
                   .arg("ФИО", -30)
                   .arg("Курс", -5)
                   .arg("Группа", -10)
                   .arg("Стипендия", -10)
                   .arg("Общежитие", -10);
            out << QString("----------------------------------------\n");
            
            for (int row = 0; row < model->rowCount(); ++row) {
                QString fullName = model->item(row, 0)->text();
                QString course = model->item(row, 1)->text();
                QString group = model->item(row, 2)->text();
                QString scholarship = model->item(row, 3)->text();
                
                out << QString("%1\t%2\t%3\t%4\t%5\n")
                       .arg(fullName, -30)
                       .arg(course, -5)
                       .arg(group, -10)
                       .arg(scholarship, -10)
                       .arg("Да", -10);
            }
            
            // Статистика (только для TXT формата)
            out << QString("\nСтатистика:\n");
            out << QString("Всего студентов: %1\n").arg(model->rowCount());
            
            double totalScholarship = 0.0;
            for (int row = 0; row < model->rowCount(); ++row) {
                totalScholarship += model->item(row, 3)->text().toDouble();
            }
            double averageScholarship = model->rowCount() > 0 ? totalScholarship / model->rowCount() : 0.0;
            out << QString("Средняя стипендия: %1 руб.\n").arg(averageScholarship, 0, 'f', 2);
        }
        
        file.close();
        
        QMessageBox::information(this, "Успех", "Отчет успешно сохранен в файл: " + fileName);
    } else {
        return; // Отмена сохранения
    }
}