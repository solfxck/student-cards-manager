#include "groupviewdialog.h"

GroupViewDialog::GroupViewDialog(Connection *conn, QWidget *parent)
    : QDialog(parent)
    , connection(conn)
    , model(new QStandardItemModel(this))
    , proxyModel(new QSortFilterProxyModel(this))
{
    setupUI();
    loadStudentGroupView();
}

void GroupViewDialog::setupUI()
{
    setWindowTitle("ФИО и группы студентов");
    setModal(false);
    resize(700, 500);
    
    mainLayout = new QVBoxLayout(this);
    
    // Настройка таблицы
    tableView = new QTableView(this);
    
    // Настраиваем модель для сортировки
    proxyModel->setSourceModel(model);
    proxyModel->setSortCaseSensitivity(Qt::CaseInsensitive);
    tableView->setModel(proxyModel);
    
    model->setHorizontalHeaderLabels({"Фамилия", "Имя", "Отчество", "Группа"});
    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->horizontalHeader()->setStretchLastSection(true);
    tableView->setSortingEnabled(true); // Включаем сортировку
    
    mainLayout->addWidget(tableView);
    
    // Настройка кнопок
    buttonLayout = new QHBoxLayout();
    
    refreshButton = new QPushButton("Обновить", this);
    connect(refreshButton, &QPushButton::clicked, this, &GroupViewDialog::onRefreshClicked);
    buttonLayout->addWidget(refreshButton);
    
    saveButton = new QPushButton("Сохранить отчет", this);
    connect(saveButton, &QPushButton::clicked, this, &GroupViewDialog::onSaveReportClicked);
    buttonLayout->addWidget(saveButton);
    
    buttonLayout->addStretch();
    
    mainLayout->addLayout(buttonLayout);
    
    // Статус и прогресс
    statusLabel = new QLabel("Готово", this);
    progressBar = new QProgressBar(this);
    progressBar->setVisible(false);
    
    QHBoxLayout *statusLayout = new QHBoxLayout();
    statusLayout->addWidget(statusLabel);
    statusLayout->addWidget(progressBar);
    
    mainLayout->addLayout(statusLayout);
}

void GroupViewDialog::loadStudentGroupView()
{
    // Показываем индикатор загрузки
    progressBar->setVisible(true);
    progressBar->setRange(0, 0); // Индикатор прогресса в режиме ожидания
    statusLabel->setText("Загрузка данных о студентах и группах...");
    
    QJsonObject response = connection->sendCommand("GET_STUDENT_GROUP_VIEW");
    
    // Скрываем индикатор загрузки
    progressBar->setVisible(false);
    progressBar->setRange(0, 100);
    
    if (response["status"].toString() == "success") {
        QJsonArray studentGroups = response["data"].toArray();
        populateTable(studentGroups);
        statusLabel->setText(QString("Загружено %1 записей").arg(studentGroups.size()));
    } else {
        statusLabel->setText("Ошибка загрузки данных");
        QMessageBox::warning(this, "Ошибка", "Не удалось загрузить список студентов и групп: " + response["message"].toString());
    }
}

void GroupViewDialog::populateTable(const QJsonArray &studentGroups)
{
    // Очищаем модель
    model->setRowCount(0);
    
    for (const auto &itemValue : studentGroups) {
        QJsonObject item = itemValue.toObject();
        
        QList<QStandardItem*> row;
        
        // Разделение ФИО на составляющие
        QString fullName = item["full_name"].toString();
        QStringList nameParts = fullName.split(" ", Qt::SkipEmptyParts);
        QString lastName = nameParts.size() > 0 ? nameParts[0] : "";
        QString firstName = nameParts.size() > 1 ? nameParts[1] : "";
        QString middleName = nameParts.size() > 2 ? nameParts[2] : "";
        
        // Фамилия
        QStandardItem *lastNameItem = new QStandardItem(lastName);
        lastNameItem->setEditable(false);
        row.append(lastNameItem);
        
        // Имя
        QStandardItem *firstNameItem = new QStandardItem(firstName);
        firstNameItem->setEditable(false);
        row.append(firstNameItem);
        
        // Отчество
        QStandardItem *middleNameItem = new QStandardItem(middleName);
        middleNameItem->setEditable(false);
        row.append(middleNameItem);
        
        // Группа
        QStandardItem *groupItem = new QStandardItem(item["group_number"].toString());
        groupItem->setEditable(false);
        row.append(groupItem);
        
        model->appendRow(row);
    }
    
    // Устанавливаем ширину колонок
    tableView->setColumnWidth(0, 120);  // Фамилия
    tableView->setColumnWidth(1, 100);  // Имя
    tableView->setColumnWidth(2, 100);  // Отчество
    tableView->setColumnWidth(3, 100);  // Группа
}

void GroupViewDialog::onRefreshClicked()
{
    loadStudentGroupView();
}

void GroupViewDialog::onSaveReportClicked()
{
    if (model->rowCount() == 0) {
        QMessageBox::information(this, "Информация", "Нет данных для сохранения");
        return;
    }
    
    // Открываем диалог сохранения
    QFileDialog dialog(this, "Сохранить отчет", "student_group_report", "CSV файлы (*.csv);;Текстовые файлы (*.txt);;Все файлы (*)");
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
        
        // Сохраняем данные в отсортированном порядке
        QString fileExtension = QFileInfo(fileName).suffix().toLower();
        
        if (fileExtension == "csv") {
            // Формат CSV - только данные без заголовков отчета для импорта
            out << QString("\"Фамилия\",\"Имя\",\"Отчество\",\"Группа\"\n");
            
            for (int row = 0; row < proxyModel->rowCount(); ++row) {
                QModelIndex sourceIndex = proxyModel->mapToSource(proxyModel->index(row, 0));
                int sourceRow = sourceIndex.row();
                
                QString lastName = model->item(sourceRow, 0)->text();
                QString firstName = model->item(sourceRow, 1)->text();
                QString middleName = model->item(sourceRow, 2)->text();
                QString group = model->item(sourceRow, 3)->text();
                
                out << QString("\"%1\",\"%2\",\"%3\",\"%4\"\n")
                       .arg(lastName.replace("\"", "\"\""))  // Экранируем кавычки
                       .arg(firstName.replace("\"", "\"\""))
                       .arg(middleName.replace("\"", "\"\""))
                       .arg(group.replace("\"", "\"\""));
            }
        } else {
            // Формат TXT (по умолчанию) - человекочитаемый формат с заголовками
            out << "Отчет о студентах и их группах\n";
            out << "===============================\n\n";
            
            // Данные студентов
            out << QString("%1\t%2\t%3\t%4\n")
                   .arg("Фамилия", -15)
                   .arg("Имя", -10)
                   .arg("Отчество", -15)
                   .arg("Группа", -10);
            out << QString("--------------------------------------------------------\n");
            
            for (int row = 0; row < proxyModel->rowCount(); ++row) {
                QModelIndex sourceIndex = proxyModel->mapToSource(proxyModel->index(row, 0));
                int sourceRow = sourceIndex.row();
                
                QString lastName = model->item(sourceRow, 0)->text();
                QString firstName = model->item(sourceRow, 1)->text();
                QString middleName = model->item(sourceRow, 2)->text();
                QString group = model->item(sourceRow, 3)->text();
                
                out << QString("%1\t%2\t%3\t%4\n")
                       .arg(lastName, -15)
                       .arg(firstName, -10)
                       .arg(middleName, -15)
                       .arg(group, -10);
            }
            
            // Статистика (только для TXT формата)
            out << QString("\nСтатистика:\n");
            out << QString("Всего студентов: %1\n").arg(model->rowCount());
            
            // Группировка по группам
            QSet<QString> groups;
            for (int row = 0; row < model->rowCount(); ++row) {
                groups.insert(model->item(row, 3)->text());
            }
            out << QString("Всего групп: %1\n").arg(groups.size());
        }
        
        file.close();
        
        QMessageBox::information(this, "Успех", "Отчет успешно сохранен в файл: " + fileName);
    } else {
        return; // Отмена сохранения
    }
}