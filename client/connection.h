#ifndef CONNECTION_H
#define CONNECTION_H

#include <QObject>
#include <QTcpSocket>
#include <QString>
#include <QTimer>
#include <QJsonObject>
#include <QJsonDocument>

class Connection : public QObject
{
    Q_OBJECT

public:
    explicit Connection(QObject *parent = nullptr);
    ~Connection();

    bool connectToServer(const QString &host, int port);
    QJsonObject sendCommand(const QString &command);
    
    // Методы для работы с авторизацией
    QJsonObject login(const QString &username, const QString &password);
    QJsonObject logout(const QString &sessionToken);
    QJsonObject createOperator(const QString &sessionToken, const QString &username, const QString &password);
    QJsonArray getAllUsers(const QString &sessionToken);
    QJsonArray getAuditLog(const QString &sessionToken);
    QJsonObject deleteUser(const QString &sessionToken, int userId);
    
    // Новые методы для работы с фильтрацией и административными функциями
    QJsonArray getFilteredStudents(const QString &searchName = "",
                                  const QString &groupFilter = "",
                                  int courseFilter = 0,
                                  double minScholarship = -1,
                                  double maxScholarship = -1,
                                  int needsDormitoryFilter = -1,  // -1: все, 0: нет, 1: да
                                  const QString &academicYearFilter = "");
                                  
    QJsonArray getLogs(int limit = 10);
    
    QJsonObject getUserByLogin(const QString &login);
    void disconnect();
    bool isConnected() const;
    
    // Методы для работы с сессией
    void setSessionToken(const QString &token);
    QString getSessionToken() const;
    void clearSession();
    bool isAuthenticated() const;
    
    // Методы для получения и установки роли пользователя
    QString getUserRole() const;
    void setUserRole(const QString &role);
    
private:
    QString sessionToken;
    QString userRole; // Поле для хранения роли пользователя

signals:
    void connectionStatusChanged(bool connected);
    void errorOccurred(const QString &error);

private slots:
    void onSocketConnected();
    void onSocketDisconnected();
    void onSocketError();
    void onReadyRead();

private:
    QTcpSocket *socket;
    QTimer *reconnectTimer;
    QString serverHost;
    int serverPort;
    bool connectionEstablished;
    
    QJsonObject processResponse(const QString &response);
};

#endif // CONNECTION_H