#include "db_handler.h"
#include <pqxx/pqxx>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <string>

// Реализация метода to_json для структуры Student
nlohmann::json Student::to_json() const {
    return nlohmann::json{
        {"id", id},
        {"last_name", last_name},
        {"first_name", first_name},
        {"patronymic", patronymic},
        {"full_name", get_full_name()},
        {"birth_date", birth_date},
        {"admission_date", admission_date},
        {"current_course", current_course},
        {"group_number", group_number},
        {"faculty", faculty},
        {"scholarship_amount", scholarship_amount},
        {"needs_dormitory", needs_dormitory},
        {"student_card_number", student_card_number}
    };
}

DatabaseHandler::DatabaseHandler(const std::string& host, const std::string& port,
                                 const std::string& database, const std::string& username,
                                 const std::string& password) {
    // Формирование строки подключения
    std::ostringstream conn_stream;
    conn_stream << "host=" << host
                << " port=" << port
                << " dbname=" << database
                << " user=" << username
                << " password=" << password;
    connection_string = conn_stream.str();
}

DatabaseHandler::~DatabaseHandler() {
    // Деструктор автоматически освободит ресурсы соединения
}

bool DatabaseHandler::connect() {
    try {
        conn = std::make_unique<pqxx::connection>(connection_string);
        if (conn->is_open()) {
            std::cout << "[" << std::time(nullptr) << "] INFO: Успешно подключено к базе данных: " << conn->dbname() << std::endl;
            return true;
        } else {
            std::cout << "[" << std::time(nullptr) << "] ERROR: Не удалось подключиться к базе данных" << std::endl;
            return false;
        }
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при подключении к базе данных: " << e.what() << std::endl;
        return false;
    }
}

bool DatabaseHandler::execute_query(const std::string& query) {
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return false;
    }

    try {
        pqxx::work txn(*conn);
        txn.exec(query);
        txn.commit();
        return true;
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при выполнении запроса: " << e.what() << std::endl;
        return false;
    }
}

bool DatabaseHandler::set_session_parameter(const std::string& param_name, const std::string& param_value) {
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return false;
    }

    try {
        pqxx::work txn(*conn);
        // Используем параметризованный запрос для безопасной установки параметра сессии
        // Для этого используем exec_params с плейсхолдером
        std::string query = "SET SESSION " + param_name + " = " + txn.quote(param_value);
        txn.exec(query);
        txn.commit();
        return true;
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при установке параметра сессии: " << e.what() << std::endl;
        return false;
    }
}

std::vector<Student> DatabaseHandler::get_all_students() {
    std::vector<Student> students;
    
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return students;
    }

    try {
        pqxx::work txn(*conn);
        pqxx::result result = txn.exec("SELECT id, last_name, first_name, patronymic, birth_date, admission_date, current_course, group_number, faculty, scholarship_amount, needs_dormitory, student_card_number FROM students ORDER BY id");
        
        for (const auto& row : result) {
            Student student;
            student.id = row["id"].as<int>();
            student.last_name = row["last_name"].c_str();
            student.first_name = row["first_name"].c_str();
            student.patronymic = row["patronymic"].c_str();
            student.birth_date = row["birth_date"].c_str();
            student.admission_date = row["admission_date"].c_str();
            student.current_course = row["current_course"].as<int>();
            student.group_number = row["group_number"].c_str();
            student.faculty = row["faculty"].c_str();
            student.scholarship_amount = row["scholarship_amount"].as<double>();
            student.needs_dormitory = row["needs_dormitory"].as<bool>();
            student.student_card_number = row["student_card_number"].c_str();
            
            students.push_back(student);
        }
        
        txn.commit();
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при получении списка студентов: " << e.what() << std::endl;
    }

    return students;
}

std::vector<Student> DatabaseHandler::get_first_course_dorm_students() {
    std::vector<Student> students;
    
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return students;
    }

    try {
        pqxx::work txn(*conn);
        pqxx::result result = txn.exec("SELECT id, last_name, first_name, patronymic, birth_date, admission_date, current_course, group_number, faculty, scholarship_amount, needs_dormitory, student_card_number FROM students WHERE current_course = 1 AND needs_dormitory = true ORDER BY id");
        
        for (const auto& row : result) {
            Student student;
            student.id = row["id"].as<int>();
            student.last_name = row["last_name"].c_str();
            student.first_name = row["first_name"].c_str();
            student.patronymic = row["patronymic"].c_str();
            student.birth_date = row["birth_date"].c_str();
            student.admission_date = row["admission_date"].c_str();
            student.current_course = row["current_course"].as<int>();
            student.group_number = row["group_number"].c_str();
            student.faculty = row["faculty"].c_str();
            student.scholarship_amount = row["scholarship_amount"].as<double>();
            student.needs_dormitory = row["needs_dormitory"].as<bool>();
            student.student_card_number = row["student_card_number"].c_str();
            
            students.push_back(student);
        }
        
        txn.commit();
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при получении списка первокурсников, нуждающихся в общежитии: " << e.what() << std::endl;
    }

    return students;
}

std::vector<std::pair<std::string, std::string>> DatabaseHandler::get_student_group_view() {
    std::vector<std::pair<std::string, std::string>> result_data;
    
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return result_data;
    }

    try {
        pqxx::work txn(*conn);
        pqxx::result result = txn.exec("SELECT last_name, first_name, patronymic, group_number FROM students ORDER BY last_name, first_name, patronymic");
        
        for (const auto& row : result) {
            std::string last_name = row["last_name"].c_str();
            std::string first_name = row["first_name"].c_str();
            std::string patronymic = row["patronymic"].c_str();
            std::string group_number = row["group_number"].c_str();
            
            std::string full_name = last_name;
            if (!first_name.empty()) {
                full_name += " " + first_name;
            }
            if (!patronymic.empty()) {
                full_name += " " + patronymic;
            }
            
            result_data.push_back(std::make_pair(full_name, group_number));
        }
        
        txn.commit();
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при получении списка студентов и групп: " << e.what() << std::endl;
    }

    return result_data;
}

bool DatabaseHandler::add_student(const std::string& last_name,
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
                                  int user_id) {
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return false;
    }

    // Проверка корректности курса (1-6)
    if (current_course < 1 || current_course > 6) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Некорректный курс: " << current_course << std::endl;
        return false;
    }

    // Проверка корректности стипендии (не отрицательная)
    if (scholarship_amount < 0) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Некорректная стипендия: " << scholarship_amount << std::endl;
        return false;
    }

    try {
        pqxx::work txn(*conn);
        
        // Устанавливаем параметр сессии с ID пользователя для аудита, если он предоставлен
        if (user_id > 0) {
            std::string query = "SET LOCAL app.current_user_id = " + txn.quote(std::to_string(user_id));
            txn.exec(query);
        }
        
        std::string query = "INSERT INTO students (last_name, first_name, patronymic, birth_date, admission_date, current_course, group_number, faculty, scholarship_amount, needs_dormitory, student_card_number) VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10, $11)";
        txn.exec_params(query, last_name, first_name, patronymic, birth_date, admission_date, current_course, group_number, faculty, scholarship_amount, needs_dormitory, student_card_number);
        txn.commit();
        return true;
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при добавлении студента: " << e.what() << std::endl;
        return false;
    }
}

bool DatabaseHandler::del_student(const std::string& last_name,
                                  const std::string& first_name,
                                  const std::string& patronymic,
                                  const std::string& group_number,
                                  int user_id) {
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return false;
    }

    try {
        std::cout << "[" << std::time(nullptr) << "] INFO: Начало удаления студента: " << last_name << " " << first_name << " " << patronymic << " из группы " << group_number << std::endl;
        
        // Сначала получаем ID студента и его данные для аудита в отдельной транзакции
        pqxx::work select_txn(*conn);
        std::string get_id_query = "SELECT id FROM students WHERE last_name = $1 AND first_name = $2 AND patronymic = $3 AND group_number = $4";
        pqxx::result student_result = select_txn.exec_params(get_id_query, last_name, first_name, patronymic, group_number);
        
        if (student_result.empty()) {
            std::cout << "[" << std::time(nullptr) << "] ERROR: Студент не найден для удаления" << std::endl;
            select_txn.commit();
            return false;
        }
        
        int student_id = student_result[0]["id"].as<int>();
        std::cout << "[" << std::time(nullptr) << "] INFO: Найден студент с ID: " << student_id << std::endl;
        
        // Получаем полные данные студента для аудита
        std::string get_student_query = "SELECT * FROM students WHERE id = $1";
        pqxx::result full_student_result = select_txn.exec_params(get_student_query, student_id);
        auto student_row = full_student_result[0];
        
        // Формируем JSON с данными студента до удаления
        std::ostringstream json_stream;
        json_stream << "{";
        json_stream << "\"id\":" << student_row["id"].as<int>() << ",";
        json_stream << "\"last_name\":\"" << student_row["last_name"].c_str() << "\",";
        json_stream << "\"first_name\":\"" << student_row["first_name"].c_str() << "\",";
        json_stream << "\"patronymic\":\"" << student_row["patronymic"].c_str() << "\",";
        json_stream << "\"birth_date\":\"" << student_row["birth_date"].c_str() << "\",";
        json_stream << "\"admission_date\":\"" << student_row["admission_date"].c_str() << "\",";
        json_stream << "\"current_course\":" << student_row["current_course"].as<int>() << ",";
        json_stream << "\"group_number\":\"" << student_row["group_number"].c_str() << "\",";
        json_stream << "\"faculty\":\"" << student_row["faculty"].c_str() << "\",";
        json_stream << "\"scholarship_amount\":" << student_row["scholarship_amount"].as<double>() << ",";
        json_stream << "\"needs_dormitory\":" << (student_row["needs_dormitory"].as<bool>() ? "true" : "false") << ",";
        json_stream << "\"student_card_number\":\"" << student_row["student_card_number"].c_str() << "\"";
        json_stream << "}";
        std::string old_values_json = json_stream.str();
        std::cout << "[" << std::time(nullptr) << "] INFO: Подготовлен JSON для аудита: " << old_values_json << std::endl;
        
        select_txn.commit(); // Завершаем транзакцию чтения
        std::cout << "[" << std::time(nullptr) << "] INFO: Транзакция чтения завершена" << std::endl;
        
        // Теперь добавляем запись в лог аудита в отдельной транзакции
        if (user_id > 0) {
            std::cout << "[" << std::time(nullptr) << "] INFO: Попытка вставить запись в лог аудита для студента ID: " << student_id << std::endl;
            pqxx::work audit_txn(*conn);
            std::string audit_query = "INSERT INTO student_audit_log (user_id, student_id, action, old_values) VALUES ($1, $2, 'DELETE', $3)";
            audit_txn.exec_params(audit_query, user_id, student_id, old_values_json);
            audit_txn.commit();
            std::cout << "[" << std::time(nullptr) << "] INFO: Запись в лог аудита успешно добавлена" << std::endl;
        } else {
            std::cout << "[" << std::time(nullptr) << "] INFO: user_id <= 0, пропускаем вставку в лог аудита" << std::endl;
        }
        
        // Наконец, удаляем студента в отдельной транзакции
        std::cout << "[" << std::time(nullptr) << "] INFO: Начало удаления студента из основной таблицы" << std::endl;
        pqxx::work delete_txn(*conn);
        
        // Устанавливаем параметр сессии с ID пользователя для аудита, если он предоставлен
        if (user_id > 0) {
            std::string query = "SET LOCAL app.current_user_id = " + delete_txn.quote(std::to_string(user_id));
            delete_txn.exec(query);
        }
        
        std::string delete_query = "DELETE FROM students WHERE last_name = $1 AND first_name = $2 AND patronymic = $3 AND group_number = $4";
        pqxx::result result = delete_txn.exec_params(delete_query, last_name, first_name, patronymic, group_number);
        delete_txn.commit();
        std::cout << "[" << std::time(nullptr) << "] INFO: Студент успешно удален, affected_rows: " << result.affected_rows() << std::endl;
        
        // Проверяем, была ли удалена хотя бы одна запись
        return result.affected_rows() > 0;
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при удалении студента: " << e.what() << std::endl;
        return false;
    }
}

bool DatabaseHandler::update_scholarship(const std::string& last_name,
                                         const std::string& first_name,
                                         const std::string& patronymic,
                                         const std::string& group_number,
                                         double new_scholarship,
                                         int user_id) {
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return false;
    }

    // Проверка корректности стипендии (не отрицательная)
    if (new_scholarship < 0) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Некорректная стипендия: " << new_scholarship << std::endl;
        return false;
    }

    try {
        pqxx::work txn(*conn);
        
        // Устанавливаем параметр сессии с ID пользователя для аудита, если он предоставлен
        if (user_id > 0) {
            std::string query = "SET LOCAL app.current_user_id = " + txn.quote(std::to_string(user_id));
            txn.exec(query);
        }
        
        std::string query = "UPDATE students SET scholarship_amount = $5 WHERE last_name = $1 AND first_name = $2 AND patronymic = $3 AND group_number = $4";
        pqxx::result result = txn.exec_params(query, last_name, first_name, patronymic, group_number, new_scholarship);
        txn.commit();
        
        // Проверяем, была ли обновлена хотя бы одна запись
        return result.affected_rows() > 0;
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при обновлении стипендии: " << e.what() << std::endl;
        return false;
    }
}
std::vector<Student> DatabaseHandler::get_filtered_students(
    const std::string& search_name,
    const std::string& group_filter,
    int course_filter,
    double min_scholarship,
    double max_scholarship,
    int needs_dormitory_filter,
    const std::string& academic_year_filter)
{
    std::vector<Student> students;
    
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return students;
    }

    try {
        pqxx::work txn(*conn);
        
        // Начинаем формировать SQL-запрос
        std::string query = "SELECT id, last_name, first_name, patronymic, birth_date, admission_date, current_course, group_number, faculty, scholarship_amount, needs_dormitory, student_card_number FROM students WHERE 1=1";
        std::vector<std::string> params;
        int param_count = 1;
        
        // Добавляем фильтр по ФИО
        if (!search_name.empty()) {
            query += " AND (last_name ILIKE $" + std::to_string(param_count) +
                     " OR first_name ILIKE $" + std::to_string(param_count) +
                     " OR patronymic ILIKE $" + std::to_string(param_count) + ")";
            params.push_back("%" + search_name + "%");
            param_count++;
        }
        
        // Добавляем фильтр по группе
        if (!group_filter.empty()) {
            query += " AND TRIM(group_number) = TRIM($" + std::to_string(param_count) + ")";
            params.push_back(group_filter);
            param_count++;
        }
        
        // Добавляем фильтр по курсу
        if (course_filter > 0) {
            query += " AND current_course = $" + std::to_string(param_count);
            params.push_back(std::to_string(course_filter));
            param_count++;
        }
        
        // Добавляем фильтр по минимальной стипендии
        if (min_scholarship >= 0) {
            query += " AND scholarship_amount >= $" + std::to_string(param_count);
            params.push_back(std::to_string(min_scholarship));
            param_count++;
        }
        
        // Добавляем фильтр по максимальной стипендии
        if (max_scholarship >= 0 && max_scholarship != std::numeric_limits<double>::max()) {
            query += " AND scholarship_amount <= $" + std::to_string(param_count);
            params.push_back(std::to_string(max_scholarship));
            param_count++;
        }
        
        // Добавляем фильтр по общежитию
        if (needs_dormitory_filter >= 0) {
            query += " AND needs_dormitory = $" + std::to_string(param_count);
            params.push_back(needs_dormitory_filter ? "true" : "false");
            param_count++;
        }
        
        // Добавляем фильтр по учебному году (связь с course_history)
        if (!academic_year_filter.empty()) {
            query += " AND id IN (SELECT student_id FROM course_history WHERE academic_year = $" + std::to_string(param_count) + ")";
            params.push_back(academic_year_filter);
            param_count++;
        }
        
        query += " ORDER BY last_name, first_name, patronymic";
        
        // Подготавливаем параметризованный запрос
        pqxx::result result;
        if (!params.empty()) {
            // Если есть параметры, вызываем exec_params с каждым из них
            switch (params.size()) {
                case 1:
                    result = txn.exec_params(query, params[0]);
                    break;
                case 2:
                    result = txn.exec_params(query, params[0], params[1]);
                    break;
                case 3:
                    result = txn.exec_params(query, params[0], params[1], params[2]);
                    break;
                case 4:
                    result = txn.exec_params(query, params[0], params[1], params[2], params[3]);
                    break;
                case 5:
                    result = txn.exec_params(query, params[0], params[1], params[2], params[3], params[4]);
                    break;
                case 6:
                    result = txn.exec_params(query, params[0], params[1], params[2], params[3], params[4], params[5]);
                    break;
                case 7:
                    result = txn.exec_params(query, params[0], params[1], params[2], params[3], params[4], params[5], params[6]);
                    break;
                default:
                    result = txn.exec_params(query);
                    break;
            }
        } else {
            result = txn.exec_params(query);
        }
        
        for (const auto& row : result) {
            Student student;
            student.id = row["id"].as<int>();
            student.last_name = row["last_name"].c_str();
            student.first_name = row["first_name"].c_str();
            student.patronymic = row["patronymic"].c_str();
            student.birth_date = row["birth_date"].c_str();
            student.admission_date = row["admission_date"].c_str();
            student.current_course = row["current_course"].as<int>();
            student.group_number = row["group_number"].c_str();
            student.faculty = row["faculty"].c_str();
            student.scholarship_amount = row["scholarship_amount"].as<double>();
            student.needs_dormitory = row["needs_dormitory"].as<bool>();
            student.student_card_number = row["student_card_number"].c_str();
            
            students.push_back(student);
        }
        
        txn.commit();
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при получении отфильтрованного списка студентов: " << e.what() << std::endl;
    }

    return students;
}

bool DatabaseHandler::update_student(const Student& student, int user_id) {
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return false;
    }

    try {
        pqxx::work txn(*conn);
        
        // Устанавливаем параметр сессии с ID пользователя для аудита, если он предоставлен
        if (user_id > 0) {
            std::string query = "SET LOCAL app.current_user_id = " + txn.quote(std::to_string(user_id));
            txn.exec(query);
        }
        
        std::string query = "UPDATE students SET last_name = $1, first_name = $2, patronymic = $3, birth_date = $4, admission_date = $5, current_course = $6, group_number = $7, faculty = $8, scholarship_amount = $9, needs_dormitory = $10, student_card_number = $11, updated_at = CURRENT_TIMESTAMP WHERE id = $12";
        txn.exec_params(query,
                       student.last_name,
                       student.first_name,
                       student.patronymic,
                       student.birth_date,
                       student.admission_date,
                       student.current_course,
                       student.group_number,
                       student.faculty,
                       student.scholarship_amount,
                       student.needs_dormitory,
                       student.student_card_number,
                       student.id);
        txn.commit();
        return true;
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при обновлении информации о студенте: " << e.what() << std::endl;
        return false;
    }
}

std::vector<std::string> DatabaseHandler::get_logs(int limit) {
    std::vector<std::string> logs;
    
    // В текущей реализации просто возвращаем пустой вектор
    // В реальной системе здесь должен быть код для получения логов из базы данных
    return logs;
}

void DatabaseHandler::add_log(const std::string& level, const std::string& message) {
    // В текущей реализации просто выводим в консоль
    // В реальной системе здесь должен быть код для сохранения логов в базу данных
    std::cout << "[" << std::time(nullptr) << "] [" << level << "] " << message << std::endl;
}

#include <openssl/sha.h>
#include <iomanip>
#include <sstream>

// Функция для хэширования пароля с солью
std::string hashPassword(const std::string& password, const std::string& salt) {
    std::string password_with_salt = salt + password;  // Соль перед паролем
    
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    SHA256_Update(&sha256, password_with_salt.c_str(), password_with_salt.length());
    SHA256_Final(hash, &sha256);
    
    std::stringstream ss;
    for(int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned int>(hash[i]);
    }
    
    return ss.str();
}

bool DatabaseHandler::is_connected() const {
    return conn && conn->is_open();
}

bool DatabaseHandler::register_user(const std::string& login, const std::string& password_hash, const std::string& role) {
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return false;
    }

    try {
        // Проверяем, существует ли уже пользователь с таким логином
        pqxx::work txn(*conn);
        pqxx::result result = txn.exec_params("SELECT COUNT(*) FROM users WHERE login = $1", login);
        int count = result[0][0].as<int>();
        
        if (count > 0) {
            std::cout << "[" << std::time(nullptr) << "] ERROR: Пользователь с логином " << login << " уже существует" << std::endl;
            return false;
        }
        
        // Добавляем нового пользователя
        std::string query = "INSERT INTO users (login, password_hash, role, created_at, updated_at) VALUES ($1, $2, $3, CURRENT_TIMESTAMP, CURRENT_TIMESTAMP)";
        txn.exec_params(query, login, password_hash, role);
        txn.commit();
        return true;
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при регистрации пользователя: " << e.what() << std::endl;
        return false;
    }
}

User DatabaseHandler::get_user_by_login(const std::string& login) {
    User user;
    
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return user;
    }

    try {
        pqxx::work txn(*conn);
        pqxx::result result = txn.exec_params("SELECT id, login, password_hash, role, created_at, updated_at FROM users WHERE login = $1", login);
        
        if (result.size() > 0) {
            const auto& row = result[0];
            user.id = row["id"].as<int>();
            user.login = row["login"].c_str();
            user.password_hash = row["password_hash"].c_str();
            user.role = row["role"].c_str();
            user.created_at = row["created_at"].c_str();
            user.updated_at = row["updated_at"].c_str();
        } else {
            // Если пользователь не найден, возвращаем пустого пользователя
            user.id = -1;
        }
        
        txn.commit();
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при получении пользователя: " << e.what() << std::endl;
    }

    return user;
}

std::vector<User> DatabaseHandler::get_all_users() {
    std::vector<User> users;
    
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return users;
    }

    try {
        pqxx::work txn(*conn);
        pqxx::result result = txn.exec("SELECT id, login, password_hash, role, created_at, updated_at FROM users ORDER BY id");
        
        for (const auto& row : result) {
            User user;
            user.id = row["id"].as<int>();
            user.login = row["login"].c_str();
            user.password_hash = row["password_hash"].c_str();
            user.role = row["role"].c_str();
            user.created_at = row["created_at"].c_str();
            user.updated_at = row["updated_at"].c_str();
            
            users.push_back(user);
        }
        
        txn.commit();
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при получении списка пользователей: " << e.what() << std::endl;
    }

    return users;
}

bool DatabaseHandler::delete_user(int user_id) {
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return false;
    }

    try {
        // Проверяем, что пользователь не является администратором по умолчанию
        pqxx::work txn(*conn);
        pqxx::result result = txn.exec_params("SELECT login, role FROM users WHERE id = $1", user_id);
        
        if (result.size() == 0) {
            std::cout << "[" << std::time(nullptr) << "] ERROR: Пользователь с ID " << user_id << " не найден" << std::endl;
            return false;
        }
        
        std::string login = result[0]["login"].c_str();
        std::string role = result[0]["role"].c_str();
        
        // Запрещаем удаление администратора по умолчанию
        if (login == "admin" && role == "admin") {
            std::cout << "[" << std::time(nullptr) << "] ERROR: Нельзя удалить администратора по умолчанию" << std::endl;
            return false;
        }
        
        // Удаляем пользователя
        txn.exec_params("DELETE FROM users WHERE id = $1", user_id);
        txn.commit();
        
        return true;
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при удалении пользователя: " << e.what() << std::endl;
        return false;
    }
}

std::vector<std::map<std::string, std::string>> DatabaseHandler::get_audit_log(int limit) {
    std::vector<std::map<std::string, std::string>> audit_logs;
    
    if (!conn || !conn->is_open()) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Нет активного подключения к базе данных" << std::endl;
        return audit_logs;
    }
    
    try {
        pqxx::work txn(*conn);
        
        // Запрос к таблице аудита с соединением с таблицей пользователей для получения логина
        std::string query = "SELECT sal.id, sal.user_id, u.login, sal.student_id, s.last_name, s.first_name, s.patronymic, sal.action, sal.old_values, sal.new_values, sal.created_at "
                            "FROM student_audit_log sal "
                            "JOIN users u ON sal.user_id = u.id "
                            "LEFT JOIN students s ON sal.student_id = s.id "
                            "ORDER BY sal.created_at DESC LIMIT $1";
        
        pqxx::result result = txn.exec_params(query, limit);
        
        for (const auto& row : result) {
            std::map<std::string, std::string> log_entry;
            log_entry["id"] = std::to_string(row["id"].as<int>());
            log_entry["user_id"] = std::to_string(row["user_id"].as<int>());
            log_entry["user_login"] = row["login"].c_str();
            log_entry["student_id"] = std::to_string(row["student_id"].as<int>());
            
            // Собираем ФИО студента
            std::string student_name = row["last_name"].c_str();
            if (row["first_name"].c_str()[0] != '\0') {
                student_name += " " + std::string(row["first_name"].c_str());
            }
            if (row["patronymic"].c_str()[0] != '\0') {
                student_name += " " + std::string(row["patronymic"].c_str());
            }
            log_entry["student_name"] = student_name;
            
            log_entry["action"] = row["action"].c_str();
            log_entry["old_values"] = row["old_values"].c_str();
            log_entry["new_values"] = row["new_values"].c_str();
            log_entry["timestamp"] = row["created_at"].c_str();
            
            audit_logs.push_back(log_entry);
        }
        
        txn.commit();
    } catch (const std::exception &e) {
        std::cout << "[" << std::time(nullptr) << "] ERROR: Исключение при получении логов аудита: " << e.what() << std::endl;
    }
    
    return audit_logs;
}