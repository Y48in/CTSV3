#include "requestmanager.h"

RequestManager::RequestManager(QObject *parent)
    : QObject{parent}
{}

bool RequestManager::addRequest(QString requestID, const std::function<void (QUrl, int, QJsonObject, QJsonDocument, QHash<int, QPair<quint32, quint32> >, QHash<int, QPair<quint32, quint32> >)> &responseHandler, int timeout)
{
    if(idHandlers.contains(requestID))
        return false;
    QSharedPointer<Request> request(new Request{responseHandler, timeout < 0 ? m_timeout : timeout}, [&](Request *request){request->deleteLater();});
    QObject::connect(request.get(), &Request::timedOut, this, [&, requestID]() {
        emit requestTimedOut(requestID);
    });
    QObject::connect(request.get(), &QObject::destroyed, this, [&, requestID]() {
        idHandlers.remove(requestID);
    });
    idHandlers.insert(requestID, request);
    return true;
}

bool RequestManager::handleResponse(QUrl endpointUrl, QString requestID, int statusCode, QJsonObject errorObject, QJsonDocument response, QHash<int, QPair<quint32, quint32> > returnedWeightRateLimits, QHash<int, QPair<quint32, quint32> > returnedOrderRateLimits)
{
    auto it = idHandlers.constFind(requestID);
    if (it != idHandlers.constEnd()) {
        auto &handler = it.value()->responseHandler;
        handler(endpointUrl, statusCode, errorObject, response, returnedWeightRateLimits, returnedOrderRateLimits);
        idHandlers.erase(it);
        return true;
    }
    else
    {
        return false;
    }
}

void RequestManager::removeRequest(QString requestID)
{
    idHandlers.remove(requestID);
}

bool RequestManager::addJsonRequest(QString requestID, const std::function<void (const QJsonDocument&)> &responseHandler, int timeout)
{
    if(jsonIDHandlers.contains(requestID))
        return false;
    QSharedPointer<JsonRequest> request(new JsonRequest{responseHandler, timeout < 0 ? m_timeout : timeout}, [&](JsonRequest *request){request->deleteLater();});
    QObject::connect(request.get(), &JsonRequest::timedOut, this, [&, requestID]() {
        emit jsonRequestTimedOut(requestID);
    });
    QObject::connect(request.get(), &QObject::destroyed, this, [&, requestID]() {
        jsonIDHandlers.remove(requestID);
    });
    jsonIDHandlers.insert(requestID, request);
    return true;
}

bool RequestManager::handleJsonResponse(QString requestID, const QJsonDocument &response)
{
    auto it = jsonIDHandlers.constFind(requestID);
    if (it != jsonIDHandlers.constEnd()) {
        auto &handler = it.value()->responseHandler;
        handler(response);
        jsonIDHandlers.erase(it);
        return true;
    }
    else
    {
        return false;
    }
}

void RequestManager::removeJsonRequest(QString requestID)
{
    jsonIDHandlers.remove(requestID);
}
