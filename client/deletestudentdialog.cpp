#include "deletestudentdialog.h"

DeleteStudentDialog::DeleteStudentDialog(Connection *conn, 
                                       const QString &fullName,
                                       const QString &group,
                                       QWidget *parent)
    : QDialog(parent)
    , connection(conn)
{
    setupUI();
    
    // Устанавливаем начальные значения, если они переданы
    if (!fullName.isEmpty()) {
        fullNameEdit->setText(fullName);
        fullNameEdit->setReadOnly(true); // Запрещаем редактирование, если значение задано
    }
    if (!group.isEmpty()) {
        groupEdit->setText(group);
        groupEdit->setReadOnly(true); // Запрещаем редактирование, если значение задано
    }
}

void DeleteStudentDialog::setupUI()
{
    setWindowTitle("Удалить студента");
    setModal(true);
    resize(400, 200);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    // Предупреждение о критичности операции
    QLabel *warningLabel = new QLabel(
        "ВНИМАНИЕ: Эта операция необратима. Студент будет удален из базы данных."
    );
    warningLabel->setStyleSheet("color: red; font-weight: bold;");
    warningLabel->setWordWrap(true);
    mainLayout->addWidget(warningLabel);
    
    // Форма для ввода данных
    QFormLayout *formLayout = new QFormLayout();
    
    fullNameEdit = new QLineEdit(this);
    fullNameEdit->setPlaceholderText("Иванов Иван Иванович");
    formLayout->addRow("ФИО студента:", fullNameEdit);
    
    groupEdit = new QLineEdit(this);
    groupEdit->setPlaceholderText("Например: 101-1");
    formLayout->addRow("Группа:", groupEdit);
    
    mainLayout->addLayout(formLayout);
    
    // Метка для предварительного просмотра
    previewLabel = new QLabel(this);
    previewLabel->setStyleSheet("font-style: italic;");
    previewLabel->setWordWrap(true);
    mainLayout->addWidget(previewLabel);
    
    // Кнопки
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    deleteButton = new QPushButton("Удалить", this);
    deleteButton->setStyleSheet("color: white; background-color: red;"); // Красная кнопка для удаления
    connect(deleteButton, &QPushButton::clicked, this, &DeleteStudentDialog::onDeleteClicked);
    buttonLayout->addWidget(deleteButton);
    
    cancelButton = new QPushButton("Отмена", this);
    connect(cancelButton, &QPushButton::clicked, this, &DeleteStudentDialog::onCancelClicked);
    buttonLayout->addWidget(cancelButton);
    
    mainLayout->addLayout(buttonLayout);
}

void DeleteStudentDialog::onDeleteClicked()
{
    QString fullName = fullNameEdit->text().trimmed();
    QString group = groupEdit->text().trimmed();
    
    // Проверяем, заполнены ли поля
    if (fullName.isEmpty() || group.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Пожалуйста, заполните все поля");
        return;
    }
    
    // Разделяем ФИО на составляющие
    QStringList nameParts = fullName.split(" ", Qt::SkipEmptyParts);
    if (nameParts.size() < 1) {
        QMessageBox::warning(this, "Ошибка", "Некорректный формат ФИО");
        return;
    }
    
    QString lastName = nameParts[0];
    QString firstName = (nameParts.size() > 1) ? nameParts[1] : "";
    QString patronymic = (nameParts.size() > 2) ? nameParts[2] : "";
    
    // Подтверждение удаления
    QString confirmationText = QString("Вы действительно хотите удалить студента:\n%1\nиз группы %2?")
                              .arg(fullName).arg(group);
    QMessageBox::StandardButton reply = QMessageBox::question(this, "Подтверждение удаления",
                                                             confirmationText,
                                                             QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::No) {
        return; // Отмена операции
    }
    
    // Формируем команду для удаления студента в новом формате
    QString command = QString("DEL_STUDENT|%1|%2|%3|%4").arg(lastName).arg(firstName).arg(patronymic).arg(group);
    
    QJsonObject response = connection->sendCommand(command);
    
    if (response["status"].toString() == "success") {
        QMessageBox::information(this, "Успех", response["message"].toString());
        accept(); // Закрываем диалог с результатом Accepted
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось удалить студента: " + response["message"].toString());
    }
}

void DeleteStudentDialog::onCancelClicked()
{
    reject(); // Закрываем диалог с результатом Rejected
}