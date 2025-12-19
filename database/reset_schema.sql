-- Скрипт для полного сброса и инициализации базы данных

-- Удаление всех таблиц в правильном порядке (с учетом внешних ключей)
DROP TABLE IF EXISTS student_audit_log CASCADE;
DROP TABLE IF EXISTS group_history CASCADE;
DROP TABLE IF EXISTS course_history CASCADE;
DROP TABLE IF EXISTS students CASCADE;
DROP TABLE IF EXISTS users CASCADE;

-- Создание и заполнение новой базы данных
\i schema_init.sql