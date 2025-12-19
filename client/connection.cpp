#include "connection.h"
#include <QDebug>
#include <QHostAddress>
#include <QJsonArray>

Connection::Connection(QObject *parent)
    : QObject(parent)
    , socket(new QTcpSocket(this))
    , reconnectTimer(new QTimer(this))
    , serverHost("localhost") // Устанавливаем хост по умолчанию
    , serverPort(7435)
    , connectionEstablished(false)
    , sessionToken("")
    , userRole("")
{
    connect(socket, &QTcpSocket::connected, this, &Connection::onSocketConnected);
    connect(socket, &QTcpSocket::disconnected, this, &Connection::onSocketDisconnected);
    connect(socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, &Connection::onSocketError);
    connect(socket, &QTcpSocket::readyRead, this, &Connection::onReadyRead);
    
    connect(reconnectTimer, &QTimer::timeout, [this]() {
        if (!isConnected()) {
            connectToServer(serverHost, serverPort);
        }
    });
    
    reconnectTimer->setInterval(5000); // Попытка переподключения каждые 5 секунд
}

Connection::~Connection()
{
    disconnect();
}

bool Connection::connectToServer(const QString &host, int port)
{
    if (isConnected()) {
        disconnect();
    }
    
    serverHost = host;
    serverPort = port;
    
    socket->connectToHost(host, port);
    
    // Ожидаем подключение в течение 5 секунд
    if (socket->waitForConnected(5000)) {
        qDebug() << "Подключено к серверу:" << host << ":" << port;
        connectionEstablished = true;
        emit connectionStatusChanged(true);
        return true;
    } else {
        qDebug() << "Ошибка подключения к серверу:" << socket->errorString();
        emit errorOccurred(socket->errorString());
        return false;
    }
}

QJsonObject Connection::sendCommand(const QString &command)
{
    // Открываем новое соединение для отправки команды
    if (!connectToServer(serverHost, serverPort)) {
        QJsonObject errorResponse;
        errorResponse["status"] = "error";
        errorResponse["message"] = "Нет подключения к серверу";
        return errorResponse;
    }
    
    // Для команд, требующих авторизации (все, кроме LOGIN, LOGOUT, REGISTER, GET_USER_BY_LOGIN),
    // добавляем токен сессии в качестве второго параметра
    QString fullCommand = command;
    QStringList parts = command.split("|");
    if (!parts.isEmpty()) {
        QString cmd = parts[0];
        // Проверяем, является ли команда одной из тех, что не требует авторизации
        if (cmd != "LOGIN" && cmd != "LOGOUT" && cmd != "REGISTER" && cmd != "GET_USER_BY_LOGIN") {
            // Добавляем токен сессии в качестве второго параметра (первый - команда)
            if (!sessionToken.isEmpty()) {
                // Пересобираем команду, вставляя токен после команды
                QStringList newParts;
                newParts << cmd << sessionToken; // Добавляем команду и токен
                for (int i = 1; i < parts.size(); i++) { // Добавляем остальные параметры
                    newParts << parts[i];
                }
                fullCommand = newParts.join("|");
            } else {
                // Если команда требует авторизации, но токен отсутствует - возвращаем ошибку
                QJsonObject errorResponse;
                errorResponse["status"] = "error";
                errorResponse["message"] = "Требуется авторизация для выполнения этой команды";
                return errorResponse;
            }
        }
        // Для команд LOGIN, LOGOUT, REGISTER, GET_USER_BY_LOGIN токен не добавляется
    }
    
    // Отправляем команду на сервер
    socket->write(fullCommand.toUtf8());
    socket->flush();
    
    // Ждем ответ от сервера
    if (socket->waitForReadyRead(5000)) { // Ждем 5 секунд
        QByteArray response = socket->readAll();
        
        // Закрываем соединение после получения ответа
        disconnect();
        
        return processResponse(QString::fromUtf8(response));
    } else {
        QJsonObject errorResponse;
        errorResponse["status"] = "error";
        errorResponse["message"] = "Таймаут ожидания ответа от сервера";
        
        // Закрываем соединение в любом случае
        disconnect();
        
        return errorResponse;
    }
}

// Новый метод для получения отфильтрованных студентов
QJsonArray Connection::getFilteredStudents(const QString &searchName,
                                          const QString &groupFilter,
                                          int courseFilter,
                                          double minScholarship,
                                          double maxScholarship,
                                          int needsDormitoryFilter,
                                          const QString &academicYearFilter)
{
    QString command = QString("GET_FILTERED_STUDENTS|%1|%2|%3|%4|%5|%6|%7")
                      .arg(searchName)
                      .arg(groupFilter)
                      .arg(courseFilter)
                      .arg(QString::number(minScholarship))
                      .arg(QString::number(maxScholarship))
                      .arg(QString::number(needsDormitoryFilter))
                      .arg(academicYearFilter);
    
    QJsonObject response = sendCommand(command);
    
    if (response["status"].toString() == "success") {
        return response["data"].toArray();
    } else {
        // Возвращаем пустой массив в случае ошибки
        return QJsonArray();
    }
}

// Новый метод для получения логов
QJsonArray Connection::getLogs(int limit)
{
    QString command = QString("GET_LOGS|%1").arg(limit);
    
    QJsonObject response = sendCommand(command);
    
    if (response["status"].toString() == "success") {
        return response["data"].toArray();
    } else {
        // Возвращаем пустой массив в случае ошибки
        return QJsonArray();
    }
}

// Новый метод для получения пользователя по логину
QJsonObject Connection::getUserByLogin(const QString &login)
{
    QString command = QString("GET_USER_BY_LOGIN|%1").arg(login);
    
    QJsonObject response = sendCommand(command);
    
    return response;
}


void Connection::disconnect()
{
    if (socket->state() == QTcpSocket::ConnectedState) {
        socket->disconnectFromHost();
        if (socket->state() != QTcpSocket::UnconnectedState) {
            socket->waitForDisconnected(1000);
        }
    }
    connectionEstablished = false;
    emit connectionStatusChanged(false);
}

bool Connection::isConnected() const
{
    return connectionEstablished && socket->state() == QTcpSocket::ConnectedState;
}

void Connection::onSocketConnected()
{
    qDebug() << "Соединение с сервером установлено";
    connectionEstablished = true;
    emit connectionStatusChanged(true);
}

void Connection::onSocketDisconnected()
{
    qDebug() << "Соединение с сервером разорвано";
    connectionEstablished = false;
    emit connectionStatusChanged(false);
    // Запускаем таймер для автоматического переподключения
    reconnectTimer->start();
}

void Connection::onSocketError()
{
    qDebug() << "Ошибка соединения:" << socket->errorString();
    connectionEstablished = false;
    emit errorOccurred(socket->errorString());
    emit connectionStatusChanged(false);
    // Запускаем таймер для автоматического переподключения
    reconnectTimer->start();
}

void Connection::onReadyRead()
{
    // Данные обрабатываются в sendCommand
}

QJsonObject Connection::login(const QString &username, const QString &password)
{
    QString command = QString("LOGIN|%1|%2").arg(username, password);
    QJsonObject response = sendCommand(command);
    
    if (response["status"].toString() == "success") {
        QString token = response["session_token"].toString();
        setSessionToken(token);
        
        // Сохраняем роль пользователя из ответа сервера
        QString role = response["role"].toString();
        setUserRole(role);
    }
    
    return response;
}

QJsonObject Connection::logout(const QString &sessionToken)
{
    // Для команды LOGOUT нужно использовать конкретный токен сессии
    // и отправить его как параметр команды
    QString command = QString("LOGOUT|%1").arg(sessionToken);
    QJsonObject response = sendCommand(command);  // sendCommand не будет добавлять токен снова, т.к. LOGOUT в списке команд без авторизации
    
    if (response["status"].toString() == "success") {
        clearSession();
    }
    
    return response;
}

QJsonObject Connection::createOperator(const QString &sessionToken, const QString &username, const QString &password)
{
    Q_UNUSED(sessionToken)  // Токен будет добавлен автоматически в sendCommand
    QString command = QString("CREATE_OPERATOR|%1|%2").arg(username, password);
    return sendCommand(command);
}

QJsonArray Connection::getAllUsers(const QString &sessionToken)
{
    Q_UNUSED(sessionToken)  // Токен будет добавлен автоматически в sendCommand
    QString command = "GET_ALL_USERS";
    QJsonObject response = sendCommand(command);
    
    if (response["status"].toString() == "success") {
        return response["data"].toArray();
    } else {
        return QJsonArray();
    }
}

QJsonArray Connection::getAuditLog(const QString &sessionToken)
{
    Q_UNUSED(sessionToken)  // Токен будет добавлен автоматически в sendCommand
    QString command = "GET_AUDIT_LOG";
    QJsonObject response = sendCommand(command);
    
    if (response["status"].toString() == "success") {
        return response["data"].toArray();
    } else {
        return QJsonArray();
    }
}

QJsonObject Connection::deleteUser(const QString &sessionToken, int userId)
{
    Q_UNUSED(sessionToken)  // Токен будет добавлен автоматически в sendCommand
    QString command = QString("DELETE_USER|%1").arg(userId);
    return sendCommand(command);
}

void Connection::setSessionToken(const QString &token)
{
    sessionToken = token;
}

QString Connection::getSessionToken() const
{
    return sessionToken;
}
void Connection::clearSession()
{
    sessionToken = "";
    userRole = ""; // Также очищаем роль при выходе из системы
}

QString Connection::getUserRole() const
{
    return userRole;
}

void Connection::setUserRole(const QString &role)
{
    userRole = role;
}

bool Connection::isAuthenticated() const
{
    return !sessionToken.isEmpty();
}


QJsonObject Connection::processResponse(const QString &response)
{
    QJsonDocument doc = QJsonDocument::fromJson(response.toUtf8());
    if (doc.isObject()) {
        return doc.object();
    } else {
        QJsonObject errorResponse;
        errorResponse["status"] = "error";
        errorResponse["message"] = "Некорректный JSON-ответ от сервера";
        return errorResponse;
    }
}