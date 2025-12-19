#include "addstudentdialog.h"
#include "studentdata.h"
#include <QDate>

AddStudentDialog::AddStudentDialog(Connection *conn, QWidget *parent)
    : QDialog(parent)
    , connection(conn)
{
    setupUI();
    validateInput(); // Изначально проверяем валидность
}

void AddStudentDialog::setupUI()
{
    setWindowTitle("Добавить студента");
    setModal(true);
    resize(400, 400);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    // Форма для ввода данных
    QFormLayout *formLayout = new QFormLayout();
    
    // Отдельные поля для ФИО
    lastNameEdit = new QLineEdit(this);
    lastNameEdit->setPlaceholderText("Иванов");
    connect(lastNameEdit, &QLineEdit::textChanged, this, &AddStudentDialog::validateInput);
    formLayout->addRow("Фамилия:", lastNameEdit);
    
    firstNameEdit = new QLineEdit(this);
    firstNameEdit->setPlaceholderText("Иван");
    connect(firstNameEdit, &QLineEdit::textChanged, this, &AddStudentDialog::validateInput);
    formLayout->addRow("Имя:", firstNameEdit);
    
    patronymicEdit = new QLineEdit(this);
    patronymicEdit->setPlaceholderText("Иванович");
    connect(patronymicEdit, &QLineEdit::textChanged, this, &AddStudentDialog::validateInput);
    formLayout->addRow("Отчество:", patronymicEdit);
    
    // Поля для дат
    birthDateEdit = new QDateEdit(this);
    birthDateEdit->setDisplayFormat("dd.MM.yyyy");
    birthDateEdit->setDate(QDate::currentDate());
    birthDateEdit->setCalendarPopup(true);
    formLayout->addRow("Дата рождения:", birthDateEdit);
    
    admissionDateEdit = new QDateEdit(this);
    admissionDateEdit->setDisplayFormat("dd.MM.yyyy");
    admissionDateEdit->setDate(QDate::currentDate());
    admissionDateEdit->setCalendarPopup(true);
    formLayout->addRow("Дата поступления:", admissionDateEdit);
    
    courseCombo = new QComboBox(this);
    for (int i = 1; i <= 6; ++i) {
        courseCombo->addItem(QString::number(i));
    }
    formLayout->addRow("Курс:", courseCombo);
    
    groupEdit = new QLineEdit(this);
    groupEdit->setPlaceholderText("Например: 101-1");
    connect(groupEdit, &QLineEdit::textChanged, this, &AddStudentDialog::validateInput);
    formLayout->addRow("Группа:", groupEdit);
    
    facultyEdit = new QLineEdit(this);
    facultyEdit->setPlaceholderText("Например: Факультет информационных технологий");
    formLayout->addRow("Факультет:", facultyEdit);
    
    scholarshipSpin = new QDoubleSpinBox(this);
    scholarshipSpin->setRange(0, 99999);
    scholarshipSpin->setSuffix(" руб.");
    scholarshipSpin->setValue(0);
    formLayout->addRow("Стипендия:", scholarshipSpin);
    
    dormitoryCheck = new QCheckBox("Нуждается в общежитии", this);
    formLayout->addRow(dormitoryCheck);
    
    studentCardEdit = new QLineEdit(this);
    studentCardEdit->setPlaceholderText("Например: ST001");
    formLayout->addRow("Номер студ. билета:", studentCardEdit);
    
    mainLayout->addLayout(formLayout);
    
    // Метка для валидации
    validationLabel = new QLabel(this);
    validationLabel->setStyleSheet("color: red;");
    validationLabel->setVisible(false);
    mainLayout->addWidget(validationLabel);
    
    // Кнопки
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    okButton = new QPushButton("OK", this);
    okButton->setEnabled(false); // Изначально отключена
    connect(okButton, &QPushButton::clicked, this, &AddStudentDialog::onOkClicked);
    buttonLayout->addWidget(okButton);
    
    cancelButton = new QPushButton("Отмена", this);
    connect(cancelButton, &QPushButton::clicked, this, &AddStudentDialog::onCancelClicked);
    buttonLayout->addWidget(cancelButton);
    
    mainLayout->addLayout(buttonLayout);
}

void AddStudentDialog::onOkClicked()
{
    // Формируем команду для добавления студента
    QString command = QString("ADD_STUDENT|%1|%2|%3|%4|%5|%6|%7|%8|%9|%10|%11")
                      .arg(lastNameEdit->text())
                      .arg(firstNameEdit->text())
                      .arg(patronymicEdit->text())
                      .arg(birthDateEdit->date().toString("yyyy-MM-dd"))
                      .arg(admissionDateEdit->date().toString("yyyy-MM-dd"))
                      .arg(courseCombo->currentText())
                      .arg(groupEdit->text())
                      .arg(facultyEdit->text())
                      .arg(QString::number(scholarshipSpin->value(), 'f', 2))
                      .arg(dormitoryCheck->isChecked() ? "1" : "0")
                      .arg(studentCardEdit->text());
    
    QJsonObject response = connection->sendCommand(command);
    
    if (response["status"].toString() == "success") {
        QMessageBox::information(this, "Успех", response["message"].toString());
        accept(); // Закрываем диалог с результатом Accepted
    } else {
        QMessageBox::warning(this, "Ошибка", "Не удалось добавить студента: " + response["message"].toString());
    }
}

void AddStudentDialog::onCancelClicked()
{
    reject(); // Закрываем диалог с результатом Rejected
}

void AddStudentDialog::validateInput()
{
    bool isValid = true;
    QString errorMessage;
    
    // Проверяем фамилию
    if (lastNameEdit->text().trimmed().isEmpty()) {
        isValid = false;
        errorMessage = "Фамилия не может быть пустой";
    }
    // Проверяем группу
    else if (groupEdit->text().trimmed().isEmpty()) {
        isValid = false;
        errorMessage = "Группа не может быть пустой";
    }
    
    // Обновляем состояние кнопки OK
    okButton->setEnabled(isValid);
    
    // Показываем/скрываем сообщение об ошибке
    validationLabel->setText(errorMessage);
    validationLabel->setVisible(!isValid);
}