#!/bin/bash

# Скрипт для полного сброса и инициализации базы данных

echo "Сброс базы данных..."

# Получаем имя базы данных из переменной окружения или используем значение по умолчанию
DB_NAME=${DB_NAME:-students_db}
DB_USER=${DB_USER:-postgres}
DB_HOST=${DB_HOST:-localhost}
DB_PORT=${DB_PORT:-5432}

# Удаляем и создаем базу данных заново
dropdb -h $DB_HOST -p $DB_PORT -U $DB_USER $DB_NAME 2>/dev/null || echo "База данных не существовала или не удалось удалить"
createdb -h $DB_HOST -p $DB_PORT -U $DB_USER $DB_NAME

# Применяем скрипт сброса
psql -h $DB_HOST -p $DB_PORT -U $DB_USER -d $DB_NAME -f reset_schema.sql

echo "База данных успешно сброшена инициализирована!"