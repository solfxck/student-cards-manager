#include "updatescholarshipdialog.h"

UpdateScholarshipDialog::UpdateScholarshipDialog(Connection *conn,
                                               const QString &fullName,
                                               const QString &group,
                                               double currentScholarship,
                                               QWidget *parent)
    : QDialog(parent)
    , connection(conn)
    , studentFullName(fullName)
    , studentGroup(group)
    , currentScholarshipAmount(currentScholarship)
{
    setupUI();
    validateInput(); // Изначально проверяем валидность
}

void UpdateScholarshipDialog::setupUI()
{
    setWindowTitle("Изменить стипендию");
    setModal(true);
    resize(400, 250);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    // Информация о студенте
    QLabel *infoLabel = new QLabel(
        QString("Изменение стипендии для студента:")
    );
    infoLabel->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(infoLabel);
    
    QLabel *studentInfoLabel = new QLabel(
        QString("ФИО: %1\nГруппа: %2").arg(studentFullName).arg(studentGroup)
    );
    studentInfoLabel->setStyleSheet("margin-left: 20px;");
    mainLayout->addWidget(studentInfoLabel);
    
    // Текущая стипендия
    currentScholarshipLabel = new QLabel(
        QString("Текущая стипендия: %1 руб.").arg(currentScholarshipAmount, 0, 'f', 2)
    );
    currentScholarshipLabel->setStyleSheet("margin: 10px 0px; color: blue;");
    mainLayout->addWidget(currentScholarshipLabel);
    
    // Форма для ввода новой стипендии
    QFormLayout *formLayout = new QFormLayout();
    
    fullNameEdit = new QLineEdit(this);
    fullNameEdit->setText(studentFullName);
    fullNameEdit->setReadOnly(true); // Запрещаем редактирование ФИО
    formLayout->addRow("ФИО:", fullNameEdit);
    
    groupEdit = new QLineEdit(this);
    groupEdit->setText(studentGroup);
    groupEdit->setReadOnly(true); // Запрещаем редактирование группы
    formLayout->addRow("Группа:", groupEdit);
    
    newScholarshipSpin = new QDoubleSpinBox(this);
    newScholarshipSpin->setRange(0, 999);
    newScholarshipSpin->setSuffix(" руб.");
    newScholarshipSpin->setValue(currentScholarshipAmount);
    connect(newScholarshipSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &UpdateScholarshipDialog::validateInput);
    formLayout->addRow("Новая стипендия:", newScholarshipSpin);
    
    mainLayout->addLayout(formLayout);
    
    // Метка для валидации
    validationLabel = new QLabel(this);
    validationLabel->setStyleSheet("color: red;");
    validationLabel->setVisible(false);
    mainLayout->addWidget(validationLabel);
    
    // Кнопки
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    updateButton = new QPushButton("Изменить", this);
    updateButton->setEnabled(false); // Изначально отключена
    connect(updateButton, &QPushButton::clicked, this, &UpdateScholarshipDialog::onUpdateClicked);
    buttonLayout->addWidget(updateButton);
    
    cancelButton = new QPushButton("Отмена", this);
    connect(cancelButton, &QPushButton::clicked, this, &UpdateScholarshipDialog::onCancelClicked);
    buttonLayout->addWidget(cancelButton);
    
    mainLayout->addLayout(buttonLayout);
}

void UpdateScholarshipDialog::onUpdateClicked()
{
    QString fullName = fullNameEdit->text().trimmed();
    QString group = groupEdit->text().trimmed();
    double newScholarship = newScholarshipSpin->value();
    
    // Разделяем ФИО на составляющие
    QStringList nameParts = fullName.split(" ", Qt::SkipEmptyParts);
    if (nameParts.size() < 1) {
        QMessageBox::warning(this, "Ошибка", "Некорректный формат ФИО");
        return;
    }
    
    QString lastName = nameParts[0];
    QString firstName = (nameParts.size() > 1) ? nameParts[1] : "";
    QString patronymic = (nameParts.size() > 2) ? nameParts[2] : "";
    
    // Формируем команду для изменения стипендии в новом формате
    QString command = QString("UPDATE_SCHOLARSHIP|%1|%2|%3|%4|%5")
                      .arg(lastName)
                      .arg(firstName)
                      .arg(patronymic)
                      .arg(group)
                      .arg(QString::number(newScholarship, 'f', 2));
    
    QJsonObject response = connection->sendCommand(command);
    
    if (response["status"].toString() == "success") {
        QMessageBox::information(this, "Успех", response["message"].toString());
        accept(); // Закрываем диалог с результатом Accepted
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось изменить стипендию: " + response["message"].toString());
    }
}

void UpdateScholarshipDialog::onCancelClicked()
{
    reject(); // Закрываем диалог с результатом Rejected
}

void UpdateScholarshipDialog::validateInput()
{
    bool isValid = true;
    QString errorMessage;
    
    // Проверяем, что новая стипендия не отрицательная
    if (newScholarshipSpin->value() < 0) {
        isValid = false;
        errorMessage = "Стипендия не может быть отрицательной";
    }
    
    // Обновляем состояние кнопки Update
    updateButton->setEnabled(isValid);
    
    // Показываем/скрываем сообщение об ошибке
    validationLabel->setText(errorMessage);
    validationLabel->setVisible(!isValid);
}