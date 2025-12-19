cmake_minimum_required(VERSION 3.10)
project(student_server)

# Устанавливаем стандарт C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Флаги компиляции
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")

# Поиск пакета Threads
find_package(Threads REQUIRED)

# Поиск библиотеки libpqxx
find_path(PQXX_INCLUDE_DIR pqxx/pqxx)
find_library(PQXX_LIBRARY pqxx)

if(NOT PQXX_INCLUDE_DIR OR NOT PQXX_LIBRARY)
    message(FATAL_ERROR "Библиотека libpqxx не найдена. Установите libpqxx-dev.")
endif()

# Поиск библиотеки PostgreSQL
find_library(PQ_LIBRARY pq)
if(NOT PQ_LIBRARY)
    message(FATAL_ERROR "Библиотека PostgreSQL (libpq) не найдена.")
endif()

# Используем локальный заголовочный файл nlohmann/json
include_directories(${PQXX_INCLUDE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})

# Определяем исходные файлы
set(SOURCES
    server.cpp
    db_handler.cpp
)

# Создаем исполняемый файл
add_executable(server ${SOURCES})

# Линковка с библиотеками
target_link_libraries(server
    ${PQXX_LIBRARY}
    ${PQ_LIBRARY}
    Threads::Threads
    ssl
    crypto
)

# Устанавливаем цель установки
install(TARGETS server DESTINATION bin)