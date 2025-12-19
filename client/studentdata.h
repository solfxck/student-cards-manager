#ifndef STUDENTDATA_H
#define STUDENTDATA_H

#include <QString>
#include <QJsonObject>
#include <QJsonArray>

// Структура для хранения данных о студенте
struct StudentData {
    int id;
    QString lastName;
    QString firstName;
    QString patronymic;
    QString birthDate;      // дата рождения в формате YYYY-MM-DD
    QString admissionDate;  // дата поступления в формате YYYY-MM-DD
    int currentCourse;
    QString groupNumber;
    QString faculty;
    double scholarshipAmount;
    bool needsDormitory;
    QString studentCardNumber;

    // Конструктор по умолчанию
    StudentData() : id(0), currentCourse(0), scholarshipAmount(0.0), needsDormitory(false) {}

    // Метод для получения полного имени
    QString getFullName() const {
        QString fullName = lastName;
        if (!firstName.isEmpty()) {
            fullName += " " + firstName;
        }
        if (!patronymic.isEmpty()) {
            fullName += " " + patronymic;
        }
        return fullName;
    }

    // Метод для создания StudentData из JSON-объекта
    static StudentData fromJsonObject(const QJsonObject &json) {
        StudentData student;
        student.id = json["id"].toInt();
        student.lastName = json["last_name"].toString();
        student.firstName = json["first_name"].toString();
        student.patronymic = json["patronymic"].toString();
        student.birthDate = json["birth_date"].toString();
        student.admissionDate = json["admission_date"].toString();
        student.currentCourse = json["current_course"].toInt();
        student.groupNumber = json["group_number"].toString();
        student.faculty = json["faculty"].toString();
        student.scholarshipAmount = json["scholarship_amount"].toDouble();
        student.needsDormitory = json["needs_dormitory"].toBool();
        student.studentCardNumber = json["student_card_number"].toString();
        return student;
    }

    // Метод для создания JSON-объекта из StudentData
    QJsonObject toJsonObject() const {
        QJsonObject json;
        json["id"] = id;
        json["last_name"] = lastName;
        json["first_name"] = firstName;
        json["patronymic"] = patronymic;
        json["birth_date"] = birthDate;
        json["admission_date"] = admissionDate;
        json["current_course"] = currentCourse;
        json["group_number"] = groupNumber;
        json["faculty"] = faculty;
        json["scholarship_amount"] = scholarshipAmount;
        json["needs_dormitory"] = needsDormitory;
        json["student_card_number"] = studentCardNumber;
        json["full_name"] = getFullName();
        return json;
    }
};

#endif // STUDENTDATA_H
