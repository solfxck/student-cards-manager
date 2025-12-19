#ifndef DB_HANDLER_H
#define DB_HANDLER_H

#include <string>
#include <vector>
#include <memory>
#include <limits>
#include "json.hpp"

#include <pqxx/pqxx>
#include <openssl/sha.h>

struct User {
    int id;
    std::string login;
    std::string password_hash;  // Хранится хэш пароля
    std::string role;           // 'admin' или 'operator'
    std::string created_at;
    std::string updated_at;
};

struct Student {
    int id;
    std::string last_name;
    std::string first_name;
    std::string patronymic;
    std::string birth_date;     // дата рождения в формате YYYY-MM-DD
    std::string admission_date; // дата поступления в формате YYYY-MM-DD
    int current_course;
    std::string group_number;
    std::string faculty;
    double scholarship_amount;
    bool needs_dormitory;
    std::string student_card_number;

    // Метод для преобразования студента в JSON
    nlohmann::json to_json() const;
    
    // Метод для получения полного имени
    std::string get_full_name() const {
        std::string full_name = last_name;
        if (!first_name.empty()) {
            full_name += " " + first_name;
        }
        if (!patronymic.empty()) {
            full_name += " " + patronymic;
        }
        return full_name;
    }
};

// Функция для хэширования пароля с солью
std::string hashPassword(const std::string& password, const std::string& salt);

class DatabaseHandler {
private:
    std::unique_ptr<pqxx::connection> conn;
    std::string connection_string;

public:
    // Конструктор с параметрами подключения
    DatabaseHandler(const std::string& host, const std::string& port,
                   const std::string& database, const std::string& username,
                   const std::string& password);
    
    // Деструктор
    ~DatabaseHandler();
    
    // Метод для проверки подключения к базе данных
    bool connect();
    
    // Метод для выполнения произвольного SQL-запроса
    bool execute_query(const std::string& query);
    
    // Метод для установки параметра сессии
    bool set_session_parameter(const std::string& param_name, const std::string& param_value);
    
    // Метод для получения логов аудита
    std::vector<std::map<std::string, std::string>> get_audit_log(int limit = 100);
    
    // Метод для получения всех студентов
    std::vector<Student> get_all_students();
    
    // Метод для получения студентов с фильтрацией
    std::vector<Student> get_filtered_students(
        const std::string& search_name = "",
        const std::string& group_filter = "",
        int course_filter = 0,
        double min_scholarship = -1,
        double max_scholarship = -1,
        int needs_dormitory_filter = -1,  // -1: все, 0: нет, 1: да
        const std::string& academic_year_filter = ""  // фильтр по учебному году
    );
    
    // Метод для получения первокурсников, нуждающихся в общежитии
    std::vector<Student> get_first_course_dorm_students();
    
    // Метод для получения ФИО студентов и их групп
    std::vector<std::pair<std::string, std::string>> get_student_group_view();
    
    // Метод для добавления нового студента
    bool add_student(const std::string& last_name,
                     const std::string& first_name,
                     const std::string& patronymic,
                     const std::string& birth_date,
                     const std::string& admission_date,
                     int current_course,
                     const std::string& group_number,
                     const std::string& faculty,
                     double scholarship_amount,
                     bool needs_dormitory,
                     const std::string& student_card_number,
                     int user_id = -1);  // ID пользователя для аудита
    
    // Метод для удаления студента по ФИО и группе
    bool del_student(const std::string& last_name,
                     const std::string& first_name,
                     const std::string& patronymic,
                     const std::string& group_number,
                     int user_id = -1);  // ID пользователя для аудита
    
    // Метод для обновления стипендии студента
    bool update_scholarship(const std::string& last_name,
                            const std::string& first_name,
                            const std::string& patronymic,
                            const std::string& group_number,
                            double new_scholarship,
                            int user_id = -1);  // ID пользователя для аудита
    
    // Метод для обновления информации о студенте
    bool update_student(const Student& student, int user_id = -1);  // ID пользователя для аудита
    
    // Метод для регистрации нового пользователя
    bool register_user(const std::string& login, const std::string& password_hash, const std::string& role);
    
    // Метод для получения информации о пользователе по логину
    User get_user_by_login(const std::string& login);
    
    // Метод для проверки, подключено ли соединение
    bool is_connected() const;
    
    // Метод для получения логов (для админ-панели)
    std::vector<std::string> get_logs(int limit = 10);
    
    // Метод для добавления лога
    void add_log(const std::string& level, const std::string& message);
    
    // Метод для получения всех пользователей
    std::vector<User> get_all_users();
    
    // Метод для удаления пользователя по ID
    bool delete_user(int user_id);
};

#endif // DB_HANDLER_H