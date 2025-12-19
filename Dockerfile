# Используем базовый образ Ubuntu
FROM ubuntu:22.04

# Устанавливаем переменные окружения
ENV DEBIAN_FRONTEND=noninteractive
ENV TZ=Europe/Moscow

# Устанавливаем временную зону
RUN ln -snf /usr/share/zoneinfo/$TZ /etc/localtime && echo $TZ > /etc/timezone

# Устанавливаем необходимые зависимости
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    libpqxx-dev \
    libssl-dev \
    libpq-dev \
    git \
    && rm -rf /var/lib/apt/lists/*

# Устанавливаем рабочую директорию
WORKDIR /app

# Копируем исходный код сервера
COPY server/ ./server/

# Создаем директорию для сборки
RUN mkdir -p server/build

# Переходим в директорию сборки и собираем сервер
WORKDIR /app/server/build
RUN cmake .. && make

# Возвращаемся в рабочую директорию
WORKDIR /app

# Устанавливаем переменные окружения для приложения
ENV DB_HOST=localhost
ENV DB_PORT=5432
ENV DB_NAME=students_db
ENV DB_USER=postgres
ENV DB_PASSWORD=1
ENV SERVER_PORT=7435

# Открываем порт, который будет использовать сервер
EXPOSE $SERVER_PORT

# Запускаем сервер
CMD ["./server/build/server"]
