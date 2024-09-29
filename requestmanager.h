#ifndef REQUESTMANAGER_H
#define REQUESTMANAGER_H

#include <QObject>
#include <QTimer>
#include <QString>
#include <QHash>
#include <QUrl>
#include <QDebug>
#include <QSharedPointer>
#include <QJsonObject>
#include <QJsonDocument>

class Request : public QObject
{
    Q_OBJECT
signals:
    void timedOut();
public:
    Request(std::function<void(QUrl, int, QJsonObject, QJsonDocument, QHash<int, QPair<quint32, quint32> >, QHash<int, QPair<quint32, quint32> >)> responseHandler, int timeout, QObject *parent = nullptr)
        : QObject{parent}
        , responseHandler(responseHandler)
    {
        if(timeout > 0)
        {
            timeoutTimer.setInterval(timeout);
            QObject::connect(&timeoutTimer, &QTimer::timeout, this, &Request::timedOut);
            timeoutTimer.start();
        }

        QObject::connect(this, &Request::timedOut, this, &QObject::deleteLater);
    }
    std::function<void(QUrl, int, QJsonObject, QJsonDocument, QHash<int, QPair<quint32, quint32> >, QHash<int, QPair<quint32, quint32> >)> responseHandler;
    QTimer timeoutTimer {this};
};
class JsonRequest : public QObject
{
    Q_OBJECT
signals:
    void timedOut();
public:
    JsonRequest(std::function<void(const QJsonDocument&)> responseHandler, int timeout, QObject *parent = nullptr)
        : QObject{parent}
        , responseHandler(responseHandler)
    {
        if(timeout > 0)
        {
            timeoutTimer.setInterval(timeout);
            QObject::connect(&timeoutTimer, &QTimer::timeout, this, &JsonRequest::timedOut);
            timeoutTimer.start();
        }

        QObject::connect(this, &JsonRequest::timedOut, this, &QObject::deleteLater);
    }
    std::function<void(const QJsonDocument&)> responseHandler;
    QTimer timeoutTimer {this};
};
class RequestManager : public QObject
{
    Q_OBJECT
public:
    explicit RequestManager(QObject *parent = nullptr);
    bool addRequest(QString requestID, const std::function<void (QUrl, int, QJsonObject, QJsonDocument, QHash<int, QPair<quint32, quint32> >, QHash<int, QPair<quint32, quint32> >)> &responseHandler, int timeout = -1);
    bool handleResponse(QUrl endpointUrl, QString requestID, int statusCode, QJsonObject errorObject, QJsonDocument response, QHash<int, QPair<quint32, quint32> > returnedWeightRateLimits, QHash<int, QPair<quint32, quint32> > returnedOrderRateLimits);
    void removeRequest(QString requestID);
    void cancelAllPendingAcks() {idHandlers.clear();}

    bool addJsonRequest(QString requestID, const std::function<void (const QJsonDocument&)> &responseHandler, int timeout = -1);
    bool handleJsonResponse(QString requestID, const QJsonDocument &response);
    void removeJsonRequest(QString requestID);
    void cancelAllPendingJsonAcks() {jsonIDHandlers.clear();}

    int timeout() const {return m_timeout;}
    void setTimeout(int newTimeout) {m_timeout = newTimeout;}

signals:
    void requestTimedOut(QString requestID);
    void jsonRequestTimedOut(QString requestID);

private:
    QHash<QString, QSharedPointer<Request> > idHandlers;
    QHash<QString, QSharedPointer<JsonRequest> > jsonIDHandlers;
    int m_timeout {10000}; // ms
};

#endif // REQUESTMANAGER_H
