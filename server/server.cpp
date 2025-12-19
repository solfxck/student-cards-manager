#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "json.hpp"
#include <ctime>
#include <csignal>
#include <cstring>
#include <sstream>
#include <algorithm>
#include <cctype>
#include "db_handler.h"
#include <openssl/sha.h>
#include <iomanip>
#include <random>

// Глобальная переменная для обработки SIGINT
volatile sig_atomic_t server_running = 1;

// Функция для форматирования времени
std::string get_timestamp() {
    std::time_t now = std::time(0);
    char buffer[100];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    return std::string(buffer);
}

// Функция логирования
void log_message(const std::string& level, const std::string& message) {
    std::cout << "[" << get_timestamp() << "] [" << level << "] " << message << std::endl;
}

// Структура для хранения информации о сессии
struct SessionInfo {
    int user_id;
    std::string role;
    std::time_t created_at;
    std::time_t last_activity;
};

// Глобальная карта активных сессий
std::map<std::string, SessionInfo> active_sessions;

// Генерация уникального токена сессии
std::string generate_session_token() {
    // Используем более простой способ генерации токена
    std::time_t now = std::time(0);
    std::string time_str = std::to_string(now);
    
    // Добавляем немного случайности
    int random_part = rand() % 10000;
    std::string random_str = std::to_string(random_part);
    
    // Создаем токен на основе времени и случайного числа
    std::string base = time_str + random_str;
    
    // Применяем SHA256 хэш для получения фиксированной длины
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    SHA256_Update(&sha256, base.c_str(), base.length());
    SHA256_Final(hash, &sha256);
    
    // Преобразуем в шестнадцатеричный формат
    std::stringstream ss;
    for(int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned int>(hash[i]);
    }
    
    return ss.str();
}

// Обработчик сигнала SIGINT
void signal_handler(int sig) {
    log_message("INFO", "Получен сигнал SIGINT, завершение работы сервера...");
    server_running = 0;
}

// Проверка, авторизован ли пользователь по токену сессии
bool is_authorized(const std::string& session_token) {
    if (session_token.empty()) {
        return false;
    }
    
    auto it = active_sessions.find(session_token);
    if (it == active_sessions.end()) {
        return false;
    }
    
    // Проверяем время жизни сессии (например, 24 часа)
    std::time_t now = std::time(0);
    if (now - it->second.last_activity > 24 * 60 * 60) { // 24 часа в секундах
        // Удаляем просроченную сессию
        active_sessions.erase(it);
        return false;
    }
    
    // Обновляем время последней активности
    active_sessions[session_token].last_activity = now;
    
    return true;
}

// Проверка прав доступа для конкретного действия
bool has_permission(const std::string& session_token, const std::string& action) {
    if (!is_authorized(session_token)) {
        return false;
    }
    
    auto it = active_sessions.find(session_token);
    if (it == active_sessions.end()) {
        return false;
    }
    
    std::string role = it->second.role;
    
    // Определяем, какие действия доступны для каждой роли
    if (role == "admin") {
        // Администратор может выполнять все действия
        return true;
    } else if (role == "operator") {
        // Оператор не может управлять пользователями или просматривать логи
        if (action == "CREATE_OPERATOR" || action == "GET_ALL_USERS" ||
            action == "GET_AUDIT_LOG" || action == "GET_LOGS") {
            return false;
        }
        // Оператор может выполнять все остальные действия
        return true;
    }
    
    return false;
}

// Функция для получения ID пользователя по токену сессии
int get_user_id_by_session(const std::string& session_token) {
    if (!is_authorized(session_token)) {
        return -1;
    }
    
    auto it = active_sessions.find(session_token);
    if (it == active_sessions.end()) {
        return -1;
    }
    
    return it->second.user_id;
}

// Вспомогательная функция для проверки авторизации
bool check_authorization(const std::string& cmd, std::vector<std::string>& params, nlohmann::json& response) {
    // Команды, не требующие авторизации
    if (cmd == "LOGIN" || cmd == "REGISTER" || cmd == "GET_USER_BY_LOGIN" || cmd == "LOGOUT") {
        return true; // Эти команды не требуют авторизации
    }
    
    // Для всех остальных команд требуется токен сессии в первом параметре
    if (params.empty()) {
        response["status"] = "error";
        response["message"] = "Для выполнения этой операции требуется токен сессии";
        return false;
    }
    
    std::string session_token = params[0];
    
    if (!is_authorized(session_token)) {
        response["status"] = "error";
        response["message"] = "Сессия недействительна или истекла. Требуется авторизация";
        return false;
    }
    
    // Удаляем токен сессии из параметров, чтобы не передавать его в основную логику
    params.erase(params.begin());
    
    // Проверяем права доступа для специфичных команд
    if (cmd == "CREATE_OPERATOR" || cmd == "GET_ALL_USERS" || cmd == "GET_AUDIT_LOG" || cmd == "GET_LOGS") {
        if (!has_permission(session_token, cmd)) {
            response["status"] = "error";
            response["message"] = "Недостаточно прав для выполнения этой операции";
            return false;
        }
    }
    
    return true;
}

// Вспомогательная функция для установки параметра сессии пользователя
bool set_user_session_parameter(DatabaseHandler& db_handler, int user_id) {
    if (user_id <= 0) {
        return false;
    }
    
    std::string user_id_str = std::to_string(user_id);
    return db_handler.set_session_parameter("app.current_user_id", user_id_str);
}

// Функция для обработки подключения клиента
void handle_client(int client_socket, DatabaseHandler& db_handler) {
    const int buffer_size = 4096;
    char buffer[buffer_size];
    
    // Читаем команду от клиента
    ssize_t bytes_read = read(client_socket, buffer, buffer_size - 1);
    if (bytes_read > 0) {
        buffer[bytes_read] = '\0';
        std::string command(buffer);
        
        log_message("INFO", "Получена команда от клиента: " + command);
        
        // Убираем символы новой строки и пробелы в конце
        command.erase(command.find_last_not_of(" \n\r\t") + 1);
        
        nlohmann::json response;
        
        // Разбор команды и параметров
        std::string cmd;
        std::vector<std::string> params;
        
        // Проверяем, содержит ли команда JSON-объект (проверяем наличие открывающей скобки где-то в начале)
        size_t json_start = command.find('{');
        if (json_start != std::string::npos && json_start < 10) { // JSON-объект должен быть в начале или после небольшой команды
            // Возможно, команда в формате JSON|токен или просто JSON
            size_t pipe_pos = command.find('|');
            std::string json_str;
            std::string token = "";
            
            if (pipe_pos != std::string::npos) {
                // Команда в формате JSON|токен
                json_str = command.substr(0, pipe_pos);
                token = command.substr(pipe_pos + 1);
            } else {
                // Команда в формате только JSON
                json_str = command;
            }
            
            try {
                nlohmann::json json_command = nlohmann::json::parse(json_str);
                
                if (json_command.contains("command")) {
                    cmd = json_command["command"];
                    
                    // Если есть токен сессии, добавляем его в параметры для авторизации
                    if (!token.empty()) {
                        params.push_back(token);
                    }
                    
                    // Если есть параметры, извлекаем их
                    if (json_command.contains("params") && json_command["params"].is_object()) {
                        nlohmann::json params_json = json_command["params"];
                        
                        // Извлекаем параметры в нужном порядке для совместимости существующими командами
                        // Для команды GET_CUSTOM_STUDENT_REPORT
                        if (cmd == "GET_CUSTOM_STUDENT_REPORT") {
                            // Извлекаем параметры в нужном порядке: search_name, group_filter, course_filter,
                            // min_scholarship, max_scholarship, needs_dormitory_filter, academic_year_filter
                            
                            // Добавляем параметры в нужном порядке
                            std::string search_name = params_json.contains("full_name") ? params_json["full_name"].get<std::string>() : "";
                            params.push_back(search_name);
                            
                            std::string group_filter = params_json.contains("group_number") ? params_json["group_number"].get<std::string>() : "";
                            params.push_back(group_filter);
                            
                            // Добавляем курс, если он есть
                            std::string course_str = params_json.contains("course") ? std::to_string(params_json["course"].get<int>()) : "0";
                            params.push_back(course_str);
                            
                            // Добавляем минимальную стипендию (если нужна для других команд)
                            std::string min_scholarship = params_json.contains("scholarship_min") ? std::to_string(params_json["scholarship_min"].get<double>()) : "-1";
                            params.push_back(min_scholarship);
                            
                            // Добавляем максимальную стипендию
                            std::string max_scholarship = params_json.contains("scholarship_max") ? std::to_string(params_json["scholarship_max"].get<double>()) : "-1";
                            params.push_back(max_scholarship);
                            
                            // Добавляем фильтр по общежитию
                            std::string dormitory_filter = "-1"; // по умолчанию - все
                            if (params_json.contains("dormitory_needed")) {
                                dormitory_filter = params_json["dormitory_needed"].get<bool>() ? "1" : "0";
                            } else if (params_json.contains("needs_dormitory")) {
                                dormitory_filter = params_json["needs_dormitory"].get<bool>() ? "1" : "0";
                            }
                            params.push_back(dormitory_filter);
                            
                            // Добавляем учебный год
                            std::string academic_year = params_json.contains("academic_year") ? params_json["academic_year"].get<std::string>() : "";
                            params.push_back(academic_year);
                        }
                    }
                } else {
                    // Если JSON-объект не содержит команды, возвращаем ошибку
                    response["status"] = "error";
                    response["message"] = "JSON-объект не содержит поля 'command'";
                    response["data"] = nlohmann::json::array();
                }
            } catch (const std::exception& e) {
                response["status"] = "error";
                response["message"] = "Ошибка парсинга JSON-команды: " + std::string(e.what());
                response["data"] = nlohmann::json::array();
            }
        } else {
            // Старый формат команды
            size_t pos = command.find('|');
            if (pos != std::string::npos) {
                cmd = command.substr(0, pos);
                std::string param_str = command.substr(pos + 1);
                
                // Разбор параметров, разделенных символом '|'
                size_t start = 0;
                size_t end = param_str.find('|');
                while (end != std::string::npos) {
                    params.push_back(param_str.substr(start, end - start));
                    start = end + 1;
                    end = param_str.find('|', start);
                }
                params.push_back(param_str.substr(start));
            } else {
                cmd = command;
            }
        }
        
        if (cmd == "GET_ALL") {
            // Проверяем авторизацию
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Получаем всех студентов из базы данных
                std::vector<Student> students = db_handler.get_all_students();
                
                // Формируем JSON-ответ
                nlohmann::json data = nlohmann::json::array();
                for (const auto& student : students) {
                    data.push_back(student.to_json());
                }
                
                response["status"] = "success";
                response["message"] = "Список всех студентов";
                response["data"] = data;
            }
        } else if (cmd == "GET_FIRSTCOURSE_DORM") {
            // Проверяем авторизацию
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Получаем первокурсников, нуждающихся в общежитии
                std::vector<Student> students = db_handler.get_first_course_dorm_students();
                
                // Формируем JSON-ответ
                nlohmann::json data = nlohmann::json::array();
                for (const auto& student : students) {
                    data.push_back(student.to_json());
                }
                
                response["status"] = "success";
                response["message"] = "Первокурсники, нуждающиеся в общежитии";
                response["data"] = data;
            }
        } else if (cmd == "GET_STUDENT_GROUP_VIEW") {
            // Проверяем авторизацию
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Получаем ФИО студентов и их группы
                std::vector<std::pair<std::string, std::string>> student_groups = db_handler.get_student_group_view();
                
                // Формируем JSON-ответ
                nlohmann::json data = nlohmann::json::array();
                for (const auto& sg : student_groups) {
                    nlohmann::json item;
                    item["full_name"] = sg.first;
                    item["group_number"] = sg.second;
                    data.push_back(item);
                }
                
                response["status"] = "success";
                response["message"] = "Список студентов и их групп";
                response["data"] = data;
            }
        } else if (cmd == "GET_FILTERED_STUDENTS") {
            // Проверяем авторизацию
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Получаем отфильтрованных студентов
                std::string search_name = "";
                std::string group_filter = "";
                int course_filter = 0;
                double min_scholarship = -1;
                double max_scholarship = -1;
                int needs_dormitory_filter = -1;
                std::string academic_year_filter = "";
                
                // Разбор параметров фильтрации
                if (params.size() >= 1) {
                    search_name = params[0];
                }
                if (params.size() >= 2) {
                    group_filter = params[1];
                }
                if (params.size() >= 3) {
                    course_filter = params[2].empty() ? 0 : std::stoi(params[2]);
                }
                if (params.size() >= 4) {
                    min_scholarship = params[3].empty() ? -1 : std::stod(params[3]);
                }
                if (params.size() >= 5) {
                    max_scholarship = params[4].empty() ? -1 : std::stod(params[4]);
                    // Защита от экстремальных значений
                    if (max_scholarship > 1e10) {
                        max_scholarship = 1e10;  // Ограничиваем максимальное значение
                    }
                }
                if (params.size() >= 6) {
                    needs_dormitory_filter = params[5].empty() ? -1 : std::stoi(params[5]);
                }
                if (params.size() >= 7) {
                    academic_year_filter = params[6];
                }
                
                std::vector<Student> students = db_handler.get_filtered_students(
                    search_name, group_filter, course_filter,
                    min_scholarship, max_scholarship,
                    needs_dormitory_filter, academic_year_filter);
                
                // Формируем JSON-ответ
                nlohmann::json data = nlohmann::json::array();
                for (const auto& student : students) {
                    data.push_back(student.to_json());
                }
                
                response["status"] = "success";
                response["message"] = "Отфильтрованный список студентов";
                response["data"] = data;
            }
        } else if (cmd == "GET_CUSTOM_STUDENT_REPORT") {
            // Проверяем авторизацию
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Извлекаем параметры фильтрации из вектора params
                // Параметры идут в порядке, соответствующем get_filtered_students
                std::string search_name = "";
                std::string group_filter = "";
                int course_filter = 0;
                double min_scholarship = -1;
                double max_scholarship = -1;
                int needs_dormitory_filter = -1;
                std::string academic_year_filter = "";
                
                // Разбор параметров фильтрации
                if (params.size() >= 1) {
                    search_name = params[0];
                }
                if (params.size() >= 2) {
                    group_filter = params[1];
                }
                if (params.size() >= 3) {
                    course_filter = params[2].empty() ? 0 : std::stoi(params[2]);
                }
                if (params.size() >= 4) {
                    min_scholarship = params[3].empty() ? -1 : std::stod(params[3]);
                }
                if (params.size() >= 5) {
                    max_scholarship = params[4].empty() ? -1 : std::stod(params[4]);
                    // Защита от экстремальных значений
                    if (max_scholarship > 1e10) {
                        max_scholarship = 1e10;  // Ограничиваем максимальное значение
                    }
                }
                if (params.size() >= 6) {
                    needs_dormitory_filter = params[5].empty() ? -1 : std::stoi(params[5]);
                }
                if (params.size() >= 7) {
                    academic_year_filter = params[6];
                }
                
                // Получаем отфильтрованных студентов
                std::vector<Student> students = db_handler.get_filtered_students(
                    search_name, group_filter, course_filter,
                    min_scholarship, max_scholarship,
                    needs_dormitory_filter, academic_year_filter);
                
                // Формируем JSON-ответ
                nlohmann::json data = nlohmann::json::array();
                for (const auto& student : students) {
                    data.push_back(student.to_json());
                }
                
                response["status"] = "success";
                response["message"] = "Отфильтрованный список студентов для отчета";
                response["data"] = data;
            }
        } else if (cmd == "ADD_STUDENT") {
            // Извлекаем токен сессии из исходной команды до вызова check_authorization
            std::string session_token = params[0]; // Токен - первый элемент params до вызова check_authorization
            int user_id = get_user_id_by_session(session_token);
            
            // Проверяем авторизацию (это удалит токен из params)
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Проверяем количество параметров (теперь минимум 8: фамилия, имя, отчество, дата рождения, дата поступления, курс, группа, факультет)
                if (params.size() < 8) {
                    response["status"] = "error";
                    response["message"] = "Неверное количество параметров для команды ADD_STUDENT. Требуется минимум 8 параметров: фамилия, имя, отчество, дата рождения, дата поступления, курс, группа, факультет";
                    response["data"] = nlohmann::json::array();
                } else {
                    try {
                        std::string last_name = params[0];
                        std::string first_name = params[1];
                        std::string patronymic = params[2];
                        std::string birth_date = params[3];
                        std::string admission_date = params[4];
                        int current_course = std::stoi(params[5]);
                        std::string group_number = params[6];
                        std::string faculty = params[7];
                        
                        // Дополнительные параметры (могут быть необязательными)
                        double scholarship_amount = 0.0;
                        bool needs_dormitory = false;
                        std::string student_card_number = "";
                        
                        if (params.size() > 8) {
                            scholarship_amount = std::stod(params[8]);
                        }
                        if (params.size() > 9) {
                            needs_dormitory = params[9] == "1";
                        }
                        if (params.size() > 10) {
                            student_card_number = params[10];
                        }
                        
                        // Проверяем корректность курса (1-6)
                        if (current_course < 1 || current_course > 6) {
                            response["status"] = "error";
                            response["message"] = "Курс должен быть от 1 до 6";
                        } else {
                            // Проверяем корректность стипендии (не отрицательная)
                            if (scholarship_amount < 0) {
                                response["status"] = "error";
                                response["message"] = "Стипендия не может быть отрицательной";
                            } else {
                                // Добавляем студента с ID пользователя для аудита
                                if (db_handler.add_student(last_name, first_name, patronymic, birth_date, admission_date, current_course, group_number, faculty, scholarship_amount, needs_dormitory, student_card_number, user_id)) {
                                    response["status"] = "success";
                                    response["message"] = "Студент успешно добавлен";
                                } else {
                                    response["status"] = "error";
                                    response["message"] = "Ошибка при добавлении студента";
                                }
                            }
                        }
                    } catch (const std::exception& e) {
                        response["status"] = "error";
                        response["message"] = "Ошибка при разборе параметров команды ADD_STUDENT: " + std::string(e.what());
                    }
                }
            }
        } else if (cmd == "DEL_STUDENT") {
            // Извлекаем токен сессии из исходной команды до вызова check_authorization
            std::string session_token = params[0]; // Токен - первый элемент params до вызова check_authorization
            int user_id = get_user_id_by_session(session_token);
            
            // Проверяем авторизацию (это удалит токен из params)
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Проверяем количество параметров (теперь нужно фамилия, имя, отчество, группа)
                if (params.size() < 4) {
                    response["status"] = "error";
                    response["message"] = "Неверное количество параметров для команды DEL_STUDENT. Требуется 4 параметра: фамилия, имя, отчество, группа";
                    response["data"] = nlohmann::json::array();
                } else {
                    std::string last_name = params[0];
                    std::string first_name = params[1];
                    std::string patronymic = params[2];
                    std::string group_number = params[3];
                    
                    // Удаляем студента с ID пользователя для аудита
                    if (db_handler.del_student(last_name, first_name, patronymic, group_number, user_id)) {
                        response["status"] = "success";
                        response["message"] = "Студент успешно удален";
                    } else {
                        response["status"] = "error";
                        response["message"] = "Ошибка при удалении студента";
                    }
                }
            }
        } else if (cmd == "UPDATE_SCHOLARSHIP") {
            // Извлекаем токен сессии из исходной команды до вызова check_authorization
            std::string session_token = params[0]; // Токен - первый элемент params до вызова check_authorization
            int user_id = get_user_id_by_session(session_token);
            
            // Проверяем авторизацию (это удалит токен из params)
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Проверяем количество параметров (после удаления токена: фамилия, имя, отчество, группа, новая стипендия = 5 параметров)
                if (params.size() != 5) {
                    response["status"] = "error";
                    response["message"] = "Неверное количество параметров для команды UPDATE_SCHOLARSHIP. Требуется 5 параметров: фамилия, имя, отчество, группа, новая стипендия";
                    response["data"] = nlohmann::json::array();
                } else {
                    try {
                        std::string last_name = params[0];
                        std::string first_name = params[1];
                        std::string patronymic = params[2];
                        std::string group_number = params[3];
                        double new_scholarship = std::stod(params[4]); // Теперь правильно - стипендия
                        
                        // Проверяем корректность стипендии (не отрицательная)
                        if (new_scholarship < 0) {
                            response["status"] = "error";
                            response["message"] = "Стипендия не может быть отрицательной";
                        } else {
                            // Обновляем стипендию с ID пользователя для аудита
                            if (db_handler.update_scholarship(last_name, first_name, patronymic, group_number, new_scholarship, user_id)) {
                                response["status"] = "success";
                                response["message"] = "Стипендия успешно обновлена";
                            } else {
                                response["status"] = "error";
                                response["message"] = "Ошибка при обновлении стипендии";
                            }
                        }
                    } catch (const std::exception& e) {
                        response["status"] = "error";
                        response["message"] = "Ошибка при разборе параметров команды UPDATE_SCHOLARSHIP: " + std::string(e.what());
                    }
                }
            }
        } else if (cmd == "GET_LOGS" && params.size() == 1) {
            // Проверяем авторизацию
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Проверяем, что пользователь - администратор (это требует дополнительной проверки в реальном приложении)
                // В текущей реализации просто возвращаем логи
                std::string limit_str = params[0];
                int limit = limit_str.empty() ? 10 : std::stoi(limit_str);
                
                // В текущей реализации возвращаем пустой список, так как функция get_logs возвращает пустой вектор
                std::vector<std::string> logs = db_handler.get_logs(limit);
                
                // Формируем JSON-ответ
                nlohmann::json data = nlohmann::json::array();
                for (const auto& log : logs) {
                    data.push_back(log);
                }
                
                response["status"] = "success";
                response["message"] = "Логи системы";
                response["data"] = data;
            }
        } else if (cmd == "GET_USER_BY_LOGIN" && params.size() == 1) {
            // Команда GET_USER_BY_LOGIN не требует проверки авторизации, так как используется для проверки существования пользователя
            // Получаем пользователя по логину (для проверки существования при регистрации)
            std::string login = params[0];
            
            User user = db_handler.get_user_by_login(login);
            
            if (user.id == -1) {
                response["status"] = "error";
                response["message"] = "Пользователь не найден";
            } else {
                response["status"] = "success";
                response["message"] = "Пользователь найден";
                nlohmann::json userData;
                userData["id"] = user.id;
                userData["login"] = user.login;
                userData["role"] = user.role;
                response["data"] = nlohmann::json::array({userData});
            }
        } else if (cmd == "REGISTER" && params.size() == 3) {
            // Команда REGISTER не требует авторизации, но может быть ограничена в реальном приложении
            // В текущей реализации оставляем без изменений, но в реальности может потребоваться проверка
            // Проверяем количество параметров
            if (params.size() != 3) {
                response["status"] = "error";
                response["message"] = "Неверное количество параметров для команды REGISTER";
                response["data"] = nlohmann::json::array();
            } else {
                std::string login = params[0];
                std::string password = params[1];
                std::string role = params[2];
                
                // Проверяем, что роль допустима
                if (role != "admin" && role != "user") {
                    response["status"] = "error";
                    response["message"] = "Недопустимая роль. Разрешены: admin, user";
                } else {
                    // Хэшируем пароль
                    std::string salt = "students_server_salt"; // В реальном приложении соль должна быть уникальной
                    std::string password_hash = ::hashPassword(password, salt);
                    
                    // Регистрируем пользователя
                    if (db_handler.register_user(login, password_hash, role)) {
                        response["status"] = "success";
                        response["message"] = "Пользователь успешно зарегистрирован";
                    } else {
                        response["status"] = "error";
                        response["message"] = "Ошибка при регистрации пользователя";
                    }
                }
            }
        } else if (cmd == "LOGIN" && params.size() == 2) {
            // Команда LOGIN не требует проверки авторизации, так как это процесс аутентификации
            // Проверяем количество параметров
            if (params.size() != 2) {
                response["status"] = "error";
                response["message"] = "Неверное количество параметров для команды LOGIN";
                response["data"] = nlohmann::json::array();
            } else {
                std::string login = params[0];
                std::string password = params[1];
                
                // Хэшируем введенный пароль
                std::string salt = "students_server_salt";
                std::string password_hash = ::hashPassword(password, salt);
                
                // Получаем пользователя из базы данных
                User user = db_handler.get_user_by_login(login);
                
                if (user.id == -1) {
                    // Пользователь не найден
                    response["status"] = "error";
                    response["message"] = "Пользователь не найден";
                } else if (user.password_hash == password_hash) {
                    // Аутентификация успешна - создаем сессию
                    std::string session_token = generate_session_token();
                    
                    SessionInfo session_info;
                    session_info.user_id = user.id;
                    session_info.role = user.role;
                    session_info.created_at = std::time(0);
                    session_info.last_activity = std::time(0);
                    
                    active_sessions[session_token] = session_info;
                    
                    response["status"] = "success";
                    response["message"] = "Успешная авторизация";
                    response["role"] = user.role;
                    response["session_token"] = session_token; // Возвращаем токен сессии
                } else {
                    // Неверный пароль
                    response["status"] = "error";
                    response["message"] = "Неверный пароль";
                }
            }
        } else if (cmd == "LOGOUT") {
            // Команда LOGOUT не требует проверки авторизации через check_authorization,
            // так как пользователь выходит из системы
            // Для команды LOGOUT требуется токен сессии в первом параметре
            if (params.empty()) {
                response["status"] = "error";
                response["message"] = "Для выполнения операции LOGOUT требуется токен сессии";
            } else {
                std::string session_token = params[0];
                
                // Удаляем сессию
                auto it = active_sessions.find(session_token);
                if (it != active_sessions.end()) {
                    active_sessions.erase(it);
                    response["status"] = "success";
                    response["message"] = "Успешный выход из системы";
                } else {
                    response["status"] = "error";
                    response["message"] = "Сессия не найдена или уже истекла";
                }
            }
        } else if (cmd == "CREATE_OPERATOR") {
            // Проверяем авторизацию - токен уже удален в check_authorization
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Создание оператора (только для администраторов)
                // После проверки авторизации в params остаются только параметры команды (без токена)
                if (params.size() != 2) {
                    response["status"] = "error";
                    response["message"] = "Неверное количество параметров для команды CREATE_OPERATOR";
                } else {
                    std::string login = params[0];
                    std::string password = params[1];
                    
                    // Хэшируем пароль
                    std::string salt = "students_server_salt";
                    std::string password_hash = ::hashPassword(password, salt);
                    
                    // Регистрируем нового оператора
                    if (db_handler.register_user(login, password_hash, "operator")) {
                        response["status"] = "success";
                        response["message"] = "Оператор успешно создан";
                    } else {
                        response["status"] = "error";
                        response["message"] = "Ошибка при создании оператора";
                    }
                }
            }
        } else if (cmd == "GET_ALL_USERS") {
            // Проверяем авторизацию - токен уже удален в check_authorization
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Получение списка всех пользователей (только для администраторов)
                // В check_authorization уже проверяются права доступа
                std::vector<User> users = db_handler.get_all_users();
                
                response["status"] = "success";
                response["message"] = "Список пользователей";
                nlohmann::json data = nlohmann::json::array();
                
                // Добавляем информацию о всех пользователях в ответ
                for (const auto& user : users) {
                    nlohmann::json user_info;
                    user_info["id"] = user.id;
                    user_info["login"] = user.login;
                    user_info["role"] = user.role;
                    data.push_back(user_info);
                }
                
                response["data"] = data;
            }
        } else if (cmd == "DELETE_USER") {
            // Проверяем авторизацию - токен уже удален в check_authorization
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Удаление пользователя (только для администраторов)
                if (params.size() != 1) {
                    response["status"] = "error";
                    response["message"] = "Неверное количество параметров для команды DELETE_USER";
                } else {
                    try {
                        int user_id = std::stoi(params[0]);
                        
                        // Проверяем, что пользователь не пытается удалить сам себя
                        // (нужно получить ID текущего пользователя из сессии)
                        // Для этого нужно переделать логику, чтобы токен не удалялся из параметров
                        // или использовать другую стратегию проверки
                        
                        if (db_handler.delete_user(user_id)) {
                            response["status"] = "success";
                            response["message"] = "Пользователь успешно удален";
                        } else {
                            response["status"] = "error";
                            response["message"] = "Ошибка при удалении пользователя";
                        }
                    } catch (const std::exception &e) {
                        response["status"] = "error";
                        response["message"] = "Ошибка при разборе параметров команды DELETE_USER: " + std::string(e.what());
                    }
                }
            }
        } else if (cmd == "UPDATE_STUDENT") {
            // Извлекаем токен сессии из исходной команды до вызова check_authorization
            std::string session_token = params[0]; // Токен - первый элемент params до вызова check_authorization
            int user_id = get_user_id_by_session(session_token);
            
            // Проверяем авторизацию (это удалит токен из params)
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Проверяем количество параметров (требуется ID, фамилия, имя, отчество, дата рождения, дата поступления, курс, группа, факультет, стипендия, общежитие, номер студ. билета)
                if (params.size() < 1) {
                    response["status"] = "error";
                    response["message"] = "Неверное количество параметров для команды UPDATE_STUDENT. Требуется минимум 1 параметров";
                    response["data"] = nlohmann::json::array();
                } else {
                    try {
                        Student student;
                        student.id = std::stoi(params[0]);
                        student.last_name = params[1];
                        student.first_name = params[2];
                        student.patronymic = params[3];
                        student.birth_date = params[4];
                        student.admission_date = params[5];
                        student.current_course = std::stoi(params[6]);
                        student.group_number = params[7];
                        student.faculty = params[8];
                        student.scholarship_amount = std::stod(params[9]);
                        student.needs_dormitory = params[10] == "1";
                        
                        // Дополнительный параметр - номер студенческого билета (может быть пустым)
                        if (params.size() > 11) {
                            student.student_card_number = params[11];
                        }
                        
                        // Проверяем корректность курса (1-6)
                        if (student.current_course < 1 || student.current_course > 6) {
                            response["status"] = "error";
                            response["message"] = "Курс должен быть от 1 до 6";
                        } else {
                            // Проверяем корректность стипендии (не отрицательная)
                            if (student.scholarship_amount < 0) {
                                response["status"] = "error";
                                response["message"] = "Стипендия не может быть отрицательной";
                            } else {
                                // Обновляем студента с ID пользователя для аудита
                                if (db_handler.update_student(student, user_id)) {
                                    response["status"] = "success";
                                    response["message"] = "Студент успешно обновлен";
                                } else {
                                    response["status"] = "error";
                                    response["message"] = "Ошибка при обновлении студента";
                                }
                            }
                        }
                    } catch (const std::exception& e) {
                        response["status"] = "error";
                        response["message"] = "Ошибка при разборе параметров команды UPDATE_STUDENT: " + std::string(e.what());
                    }
                }
            }
        } else if (cmd == "GET_AUDIT_LOG") {
            // Проверяем авторизацию
            if (!check_authorization(cmd, params, response)) {
                // Ответ уже сформирован в check_authorization
            } else {
                // Получение логов аудита (только для администраторов)
                std::vector<std::map<std::string, std::string>> audit_logs = db_handler.get_audit_log(100); // по умолчанию 100 записей
                
                // Формируем JSON-ответ
                nlohmann::json data = nlohmann::json::array();
                for (const auto& log : audit_logs) {
                    nlohmann::json log_entry;
                    log_entry["id"] = std::stoi(log.at("id"));
                    log_entry["user_id"] = std::stoi(log.at("user_id"));
                    log_entry["user"] = log.at("user_login");
                    log_entry["student_id"] = std::stoi(log.at("student_id"));
                    
                    // Обработка возможного отсутствия имени студента (для DELETE-записей)
                    std::string student_name = "";
                    auto student_name_it = log.find("student_name");
                    if (student_name_it != log.end()) {
                        student_name = student_name_it->second;
                    }
                    log_entry["student_name"] = student_name;
                    
                    log_entry["action"] = log.at("action");
                    
                    // Обработка JSON-полей old_values и new_values
                    auto old_values_it = log.find("old_values");
                    if (old_values_it != log.end() && !old_values_it->second.empty()) {
                        // Попытаемся распарсить JSON, если не получится - просто сохраним как строку
                        try {
                            log_entry["old_values"] = nlohmann::json::parse(old_values_it->second);
                        } catch (...) {
                            log_entry["old_values"] = old_values_it->second;
                        }
                    } else {
                        log_entry["old_values"] = nlohmann::json::object();
                    }
                    
                    auto new_values_it = log.find("new_values");
                    if (new_values_it != log.end() && !new_values_it->second.empty()) {
                        try {
                            log_entry["new_values"] = nlohmann::json::parse(new_values_it->second);
                        } catch (...) {
                            log_entry["new_values"] = new_values_it->second;
                        }
                    } else {
                        log_entry["new_values"] = nlohmann::json::object();
                    }
                    
                    log_entry["timestamp"] = log.at("timestamp");
                    
                    // Создаем описание изменения на основе типа действия
                    std::string description = "";
                    if (log.at("action") == "INSERT") {
                        description = "Добавлен студент: " + student_name;
                    } else if (log.at("action") == "UPDATE") {
                        description = "Обновлены данные студента: " + student_name;
                    } else if (log.at("action") == "DELETE") {
                        description = "Удален студент: " + student_name;
                    } else {
                        description = "Неизвестное действие с данными студента: " + student_name;
                    }
                    log_entry["description"] = description;
                    
                    data.push_back(log_entry);
                }
                
                response["status"] = "success";
                response["message"] = "Логи аудита";
                response["data"] = data;
            }
        } else {
            // Неизвестная команда
            response["status"] = "error";
            response["message"] = "Неизвестная команда: " + cmd;
            response["data"] = nlohmann::json::array();
        }
        
        std::string response_str = response.dump();
        response_str += "\n";  // Добавляем разделитель в конец сообщения
        
        // Логируем отправляемый ответ для отладки
        log_message("DEBUG", "Отправляемый JSON-ответ: " + response_str);
        
        // Отправляем ответ клиенту
        send(client_socket, response_str.c_str(), response_str.length(), 0);
        
        // Закрываем соединение после отправки ответа
        shutdown(client_socket, SHUT_WR);
        // Читаем оставшиеся данные (если есть), чтобы корректно закрыть соединение
        char buffer_temp[1024];
        while (read(client_socket, buffer_temp, sizeof(buffer_temp)-1) > 0);
    } else if (bytes_read == 0) {
        log_message("INFO", "Клиент отключился");
    } else {
        log_message("ERROR", "Ошибка при чтении данных от клиента");
    }
    
    // Закрываем сокет клиента
    close(client_socket);
}


int main() {
    // Устанавливаем обработчик сигнала SIGINT
    signal(SIGINT, signal_handler);
    
    // Получаем настройки из переменных окружения
    const char* db_host = getenv("DB_HOST") ? getenv("DB_HOST") : "localhost";
    const char* db_port = getenv("DB_PORT") ? getenv("DB_PORT") : "5432";
    const char* db_name = getenv("DB_NAME") ? getenv("DB_NAME") : "students_db";
    const char* db_user = getenv("DB_USER") ? getenv("DB_USER") : "postgres";
    const char* db_password = getenv("DB_PASSWORD") ? getenv("DB_PASSWORD") : "1";
    const char* server_port_env = getenv("SERVER_PORT") ? getenv("SERVER_PORT") : "7435";
    int server_port = atoi(server_port_env);
    
    log_message("INFO", "Запуск сервера с настройками:");
    log_message("INFO", "  DB_HOST: " + std::string(db_host));
    log_message("INFO", "  DB_PORT: " + std::string(db_port));
    log_message("INFO", "  DB_NAME: " + std::string(db_name));
    log_message("INFO", "  DB_USER: " + std::string(db_user));
    log_message("INFO", "  SERVER_PORT: " + std::to_string(server_port));
    
    // Создаем экземпляр DatabaseHandler с параметрами из переменных окружения
    DatabaseHandler db_handler(db_host, db_port, db_name, db_user, db_password);
    
    log_message("INFO", "Инициализация подключения к базе данных...");
    
    // Подключаемся к базе данных
    if (!db_handler.connect()) {
        log_message("ERROR", "Не удалось подключиться к базе данных, завершение работы сервера");
        return 1;
    }
    
    // Создаем TCP-сокет
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        log_message("ERROR", "Не удалось создать сокет");
        return 1;
    }
    
    // Устанавливаем опцию сокета для повторного использования адреса
    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        log_message("ERROR", "Не удалось установить опцию сокета SO_REUSEADDR");
        close(server_socket);
        return 1;
    }
    
    // Настраиваем адрес сервера
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port); // Порт из переменной окружения
    server_addr.sin_addr.s_addr = INADDR_ANY; // Принимаем соединения на любом интерфейсе
    
    // Привязываем сокет к адресу
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        log_message("ERROR", "Не удалось привязать сокет к адресу");
        close(server_socket);
        return 1;
    }
    
    // Начинаем прослушивание
    if (listen(server_socket, 10) < 0) {
        log_message("ERROR", "Ошибка при начале прослушивания");
        close(server_socket);
        return 1;
    }
    
    log_message("INFO", "Сервер запущен на порту " + std::to_string(server_port));
    
    // Основной цикл сервера
    while (server_running) {
        // Принимаем подключение клиента
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_len);
        
        if (client_socket < 0) {
            if (server_running) { // Если сервер еще работает, это ошибка
                log_message("ERROR", "Ошибка при принятии подключения клиента");
            }
            continue;
        }
        
        // Выводим информацию о подключении
        std::string client_ip = inet_ntoa(client_addr.sin_addr);
        int client_port = ntohs(client_addr.sin_port);
        log_message("INFO", "Новое подключение от " + client_ip + ":" + std::to_string(client_port));
        
        // Создаем новый поток для обработки клиента
        std::thread client_thread(handle_client, client_socket, std::ref(db_handler));
        client_thread.detach(); // Отсоединяем поток, чтобы не ждать его завершения
    }
    
    log_message("INFO", "Закрытие серверного сокета...");
    close(server_socket);
    
    log_message("INFO", "Сервер остановлен");
    
    return 0;
}