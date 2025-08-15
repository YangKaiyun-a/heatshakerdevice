#ifndef HTTPSERVERHANDLER_H
#define HTTPSERVERHANDLER_H

#include <QObject>
#include <QHttpServer>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDateTime>
#include <QtConcurrent/QtConcurrentRun>


class HttpServerHandler : public QObject
{
Q_OBJECT
public:
    explicit HttpServerHandler(quint16 port, QObject *parent = nullptr);

private:
    void setUpRoutes();
    void handleRequest(const QHttpServerRequest &request, QHttpServerResponder responder, const QString &action);
    QJsonObject processRequest(const QHttpServerRequest &request, const QString &action);

private:
    QHttpServer m_httpServer;
    quint16 m_port;
    QThreadPool *m_threadPool = nullptr;
};

#endif // HTTPSERVERHANDLER_H
