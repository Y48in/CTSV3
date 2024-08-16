#include "bingx.h"
#include "qcompressor.h"

BingX::BingX(QObject *parent)
    : IBroker{parent}
{
    BrokerEndpoint endpoint;
    {
        endpoint.environment = BrokerEnvironment::MainNet;
        endpoint.market = MarketType::Spot;
        endpoint.url = QUrl {"https://open-api.bingx.com"};
        restEndpoints[endpoint.environment][endpoint.market] = endpoint;
    }
    {
        endpoint.environment = BrokerEnvironment::MainNet;
        endpoint.market = MarketType::Spot;
        endpoint.url = QUrl {"wss://open-api-ws.bingx.com/market"};
        spotPublicWebSocketStreamEndpoints[endpoint.environment] = endpoint;
    }
    {
        endpoint.environment = BrokerEnvironment::MainNet;
        endpoint.market = MarketType::Spot;
        endpoint.url = QUrl {"wss://open-api-ws.bingx.com/market"};
        spotPrivateWebSocketStreamEndpoints[endpoint.environment] = endpoint;
    }
}

BrokerType::BrokerTypeEnum BingX::brokerType() const
{
    return BrokerType::BingX;
}

void BingX::openPrivateStream(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market)
{
    if(market != MarketType::Spot)
        return;
    recordLog(Logger::Green, Logger::Operational, QStringLiteral("Environment %1 account %2 market %3 called openPrivateStream").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(market)));
    // return if socket is not in disconnected state
    // first generate a new listenKey, then open the webSocket connection
    // start reconnectionTimer to retry if failed
    // on receiving listenKey, before opening, return if the socket is already connected
    auto &brokerAccountObject = createAndReturnBrokerAccountObject(environment, credentials);
    if(brokerAccountObject->privateSpotWebSocket.webSocketConnection.state() != QAbstractSocket::UnconnectedState)
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 account %2 market %3 called openPrivateStream but it is not in disconnected state. returning.").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(market)));
        return;
    }
    brokerAccountObject->privateSpotStreamRequired = true;
    brokerAccountObject->privateSpotWebSocket.reconnectTimer.start();
    auto responseHandler = [=, this](int statusCode, QJsonObject errorObject, QJsonDocument response) {
        // indicates a successful response
        if(statusCode == 200)
        {
            QJsonObject responseObject = response.object();
            auto &brokerAccountObject = createAndReturnBrokerAccountObject(environment, credentials);
            auto &privateStream = brokerAccountObject->privateSpotWebSocket;
            privateStream.listenKey = responseObject.value("listenKey").toString().toUtf8();
            recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 new listenKey: %4").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(market)).arg(privateStream.listenKey.last(4)));
            // now try to open the user data stream websocket
            QWebSocket &webSocketConnection = privateStream.webSocketConnection;
            if(webSocketConnection.state() != QAbstractSocket::UnconnectedState)
                return;
            QUrl requestUrl {privateStream.url};
            QUrlQuery query;
            query.addQueryItem("listenKey", QUrl::toPercentEncoding(privateStream.listenKey));
            requestUrl.setQuery(query);
            webSocketConnection.open(requestUrl);
        }
        else
        {
            int errorCode = errorObject.value("code").toInt();
            QString errorDescription = errorObject.value("msg").toString();
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 openPrivateStream received status %4: request failed with error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(market)).arg(statusCode).arg(errorCode).arg(errorDescription));
        }
    };
    QMap<QString, QString> parameters;
    prepareAndSendAPIRequest(static_cast<QObject *>(this), environment, market, "Generate ListenKey", 0, "/openApi/user/auth/userDataStream", HTTPRequestType::POST, "", parameters, BrokerAPIRequestSecurityType::PRIVATE, responseHandler, brokerAccountObject);
}

void BingX::extendPrivateStreamListenKey(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market)
{
    if(market != MarketType::Spot)
        return;
    recordLog(Logger::Green, Logger::Operational, QStringLiteral("Environment %1 account %2 market %3 called extendPrivateStreamListenKey").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(market)));
    // send extend listenKey validity command
    auto &brokerAccountObject = createAndReturnBrokerAccountObject(environment, credentials);
    auto &privateStream = brokerAccountObject->privateSpotWebSocket;
    QByteArray listenKey = privateStream.listenKey;
    auto responseHandler = [=, this](int statusCode, QJsonObject errorObject, QJsonDocument response) {
        // indicates a successful response
        if(statusCode == 200)
        {
            recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 extended listen key %4 successfully").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(market), listenKey.last(4)));
        }
        else
        {
            int errorCode = errorObject.value("code").toInt();
            QString errorDescription = errorObject.value("msg").toString();
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 extendPrivateStreamListenKey received status %4: request failed with error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(market)).arg(statusCode).arg(errorCode).arg(errorDescription));
        }
    };
    QMap<QString, QString> parameters;
    parameters.insert("listenKey", listenKey);
    prepareAndSendAPIRequest(static_cast<QObject *>(this), environment, market, "Extend ListenKey", 0, "/openApi/user/auth/userDataStream", HTTPRequestType::PUT, "", parameters, BrokerAPIRequestSecurityType::PRIVATE, responseHandler, brokerAccountObject);
}

void BingX::handleSpotPrivateStreamBinaryMessageReceived(const QSharedPointer<BrokerAccountDetails> &account, const QByteArray &message)
{
    auto &endpoint = account->privateSpotWebSocket;
    QByteArray uncompressedMessage;
    QCompressor::gzipDecompress(message, uncompressedMessage);
    QJsonDocument jsonDoc = QJsonDocument::fromJson(uncompressedMessage);
    QJsonObject jsonObject = jsonDoc.object();
    QJsonValue dataTypeJsonValue = jsonObject.value("dataType");
    if(!dataTypeJsonValue.isUndefined())
    {
        // it means the data is order update data
        if(dataTypeJsonValue.toString() == "spot.executionReport")
        {
            QJsonObject dataObject = jsonObject.value("data").toObject();
            BingXSpotOrderUpdateReport report;
            QString tradingPairString = dataObject.value("s").toString();
            QStringList tradingPairStringSplit = tradingPairString.split('-');
            if(tradingPairStringSplit.size() < 2)
                return;
            report.eventType = dataObject.value("e").toString();
            report.tradingPair = TradingPair {Currency {tradingPairStringSplit[0]}, Currency {tradingPairStringSplit[1]}};
            report.orderSide = dataObject.value("S").toString() == "BUY" ? OrderSide::Buy : OrderSide::Sell;
            QString orderTypeString = dataObject.value("o").toString();
            report.orderType = orderTypeString == "MARKET" ? BingXSpotOrderType::Market : orderTypeString == "LIMITED" ? BingXSpotOrderType::Limit : orderTypeString == "TAKE_STOP_Limit" ? BingXSpotOrderType::Take_Stop_Limit : orderTypeString == "TAKE_STOP_MARKET" ? BingXSpotOrderType::Take_Stop_Market : orderTypeString == "TRIGGER_Limit" ? BingXSpotOrderType::Trigger_Limit : BingXSpotOrderType::Trigger_Market;
            report.originalOrderBaseQuantity = dataObject.value("q").toDouble();
            report.originalOrderBasePrice = dataObject.value("p").toDouble();
            report.transactionType = dataObject.value("x").toString();
            QString orderStatusString = dataObject.value("X").toString();
            report.orderStatus = orderStatusString == "NEW" ? BingXSpotOrderStatus::NEW : orderStatusString == "PENDING" ? BingXSpotOrderStatus::PENDING : orderStatusString == "PARTIALLY_FILLED" ? BingXSpotOrderStatus::PARTIALLY_FILLED : orderStatusString == "FILLED" ? BingXSpotOrderStatus::FILLED : orderStatusString == "CANCELED" ? BingXSpotOrderStatus::CANCELED : BingXSpotOrderStatus::FAILED;
            report.orderID = dataObject.value("i").toString();
            report.lastTransactionBaseQuantity = dataObject.value("l").toDouble();
            report.accumulatedBaseQuantity = dataObject.value("z").toDouble();
            report.lastTransactionBasePrice = dataObject.value("L").toDouble();
            report.feeQuantity = dataObject.value("n").toDouble();
            report.currencyUsedForFee = Currency {dataObject.value("N").toString()};
            report.transactionTime = QDateTime::fromMSecsSinceEpoch(dataObject.value("T").toInteger());
            report.transactionID = dataObject.value("t").toString();
            report.orderCreationTime = QDateTime::fromMSecsSinceEpoch(dataObject.value("O").toInteger());
            report.accumulatedTransactionQuoteQuantity = dataObject.value("Z").toDouble();
            report.lastTransactionQuoteQuantity = dataObject.value("Y").toDouble();
            report.originalQuoteQuantity = dataObject.value("Q").toDouble();
            emit spotOrderUpdateReport(account->environment, account->credentials, report);
            return;
        }
        return;
    }
    QJsonValue eventTypeJsonValue = jsonObject.value("e");
    if(!eventTypeJsonValue.isUndefined())
    {
        // it means the data is account balance update data
        if(eventTypeJsonValue.toString() == "ACCOUNT_UPDATE")
        {
            QJsonValue assetsJsonValue = jsonObject.value("a");
            QJsonObject assetsJsonObject = assetsJsonValue.toObject();
            QJsonArray changedAssetBalanceArray = assetsJsonObject.value("B").toArray();
            for(auto entry : changedAssetBalanceArray)
            {
                QJsonObject assetChangeDeteils = entry.toObject();
                Currency currency {assetChangeDeteils.value("a").toString()};
                double freeQuantity = assetChangeDeteils.value("cw").toDouble();
                double lockedQuantity = assetChangeDeteils.value("lk").toDouble();
                emit spotBalanceChanged(account->environment, account->credentials, currency, freeQuantity, lockedQuantity);
            }
            return;
        }
        return;
    }
    QJsonValue pingJsonValue = jsonObject.value("ping");
    if(!pingJsonValue.isUndefined())
    {
        // respond with pong
        QJsonObject pongResponse;
        pongResponse.insert("pong", pingJsonValue);
        QJsonValue timeFieldJsonValue = jsonObject.value("time");
        pongResponse.insert("time", timeFieldJsonValue);
        endpoint.webSocketConnection.sendTextMessage(QJsonDocument(pongResponse).toJson());
        recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 received ping, responded with pong. time field: %5").arg(BrokerEnvironment::getStringRepresentation(account->environment), account->credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot), account->privateSpotWebSocket.url.toDisplayString(), timeFieldJsonValue.toString()));
        return;
    }
    QJsonValue idJsonValue = jsonObject.value("id");
    if(!idJsonValue.isUndefined())
    {
        // it means the data is ack/nack data related to a request
        QString id = idJsonValue.toString();
        endpoint.webSocketRequestManager.handleJsonResponse(id, jsonDoc);
        return;
    }
}

void BingX::sendWebSocketStreamRequest(QHash<QString, QString> params, std::function<void (QJsonDocument)> responseHandler, WebSocketStreamEndpoint &webSocketEndpointObject)
{
    QString requestID = fetchUniqueID();
    webSocketEndpointObject.webSocketRequestManager.addJsonRequest(requestID, responseHandler);
    QJsonObject requestJson;
    requestJson.insert("id", requestID);
    QHashIterator<QString, QString> i(params);
    while(i.hasNext())
    {
        i.next();
        const auto &key = i.key();
        const auto &value = i.value();
        requestJson.insert(key, value);
    }
    webSocketEndpointObject.webSocketConnection.sendTextMessage(QJsonDocument(requestJson).toJson());
}

QSharedPointer<BingX::BrokerAccountDetails> &BingX::createAndReturnBrokerAccountObject(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials)
{
    if(!managedBrokerAccounts[environment].contains(credentials))
    {
        QSharedPointer<BrokerAccountDetails> brokerAccountDetails {new BrokerAccountDetails};
        brokerAccountDetails->credentials = credentials;
        brokerAccountDetails->environment = environment;
        auto initializeForSpot = [&]() {
            auto &privateStream = brokerAccountDetails->privateSpotWebSocket;
            privateStream.environment = BrokerEnvironment::MainNet;
            privateStream.market = MarketType::Spot;
            privateStream.url = spotPrivateWebSocketStreamEndpoints[BrokerEnvironment::MainNet].url;
            privateStream.reconnectTimer.setInterval(30000);
            privateStream.extendListenKeyTimer.setInterval(1000*60*30);
            QWeakPointer<BrokerAccountDetails> brokerAccountWeakPtr = brokerAccountDetails;
            QObject::connect(&privateStream.webSocketConnection, &QWebSocket::disconnected, this, [=, this]() {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                recordLog(Logger::Yellow, Logger::Infrastructural, QStringLiteral("Environment %1 account %2 market %3 private stream %4 disconnected").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                brokerAccountSptr->privateSpotWebSocket.extendListenKeyTimer.stop();
                if(!brokerAccountSptr->privateSpotStreamRequired)
                    return;
                brokerAccountSptr->privateSpotWebSocket.reconnectTimer.start();
            });
            QObject::connect(&brokerAccountDetails->privateSpotWebSocket.extendListenKeyTimer, &QTimer::timeout, this, [=, this]() {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 extending listenKey %5").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()).arg(brokerAccountSptr->privateSpotWebSocket.listenKey.last(4)));
                extendPrivateStreamListenKey(environment, brokerAccountSptr->credentials, MarketType::Spot);
            });
            QObject::connect(&brokerAccountDetails->privateSpotWebSocket.webSocketConnection, &QWebSocket::pong, this, [=, this](quint64 elapsedTime, const QByteArray &payload) {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 pong received: %5ms").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()).arg(elapsedTime));
                brokerAccountSptr->privateSpotWebSocket.latencyMS = elapsedTime;
            });
            QObject::connect(&brokerAccountDetails->privateSpotWebSocket.webSocketConnection, &QWebSocket::errorOccurred, this, [=, this](QAbstractSocket::SocketError error) {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()).arg(error).arg(brokerAccountSptr->privateSpotWebSocket.webSocketConnection.errorString()));
            });
            QObject::connect(&brokerAccountDetails->privateSpotWebSocket.webSocketConnection, &QWebSocket::connected, this, [=, this]() {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 connected").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                brokerAccountSptr->privateSpotWebSocket.extendListenKeyTimer.start();
                brokerAccountSptr->privateSpotWebSocket.reconnectTimer.stop();
                // subscribe to all private streams
                QHash<QString, QString> params;
                params["reqType"] = "sub";
                {
                    // subscribe to order updates
                    recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 subscribing to order updates...").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                    params["dataType"] = "spot.executionReport";
                    auto responseHandler = [=, this](const QJsonDocument &response) {
                        QJsonObject responseObject = response.object();
                        int code = responseObject.value("code").toInt();
                        if(code == 0)
                        {
                            recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 subscription to order updates successful").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                        }
                        else
                        {
                            QString errorDescription = responseObject.value("msg").toString();
                            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 subscription to order updates failed: Error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot)).arg(code).arg(errorDescription));
                        }
                    };
                    sendWebSocketStreamRequest(params, responseHandler, brokerAccountSptr->privateSpotWebSocket);
                }
                {
                    // subscribe to order updates
                    recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 subscribing to balance changes...").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                    params["dataType"] = "ACCOUNT_UPDATE";
                    auto responseHandler = [=, this](const QJsonDocument &response) {
                        QJsonObject responseObject = response.object();
                        int code = responseObject.value("code").toInt();
                        if(code == 0)
                        {
                            recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 subscription to balance changes successful").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                        }
                        else
                        {
                            QString errorDescription = responseObject.value("msg").toString();
                            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 subscription to balance changes failed: Error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot)).arg(code).arg(errorDescription));
                        }
                    };
                    sendWebSocketStreamRequest(params, responseHandler, brokerAccountSptr->privateSpotWebSocket);
                }
            });
            QObject::connect(&brokerAccountDetails->privateSpotWebSocket.webSocketConnection, &QWebSocket::binaryMessageReceived, this, [=, this](const QByteArray &message) {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                handleSpotPrivateStreamBinaryMessageReceived(brokerAccountSptr, message);
            });
            QObject::connect(&brokerAccountDetails->privateSpotWebSocket.webSocketConnection, &QWebSocket::textMessageReceived, this, [&](const QString &message) {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                recordLog(Logger::Green, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 private stream %4 text message received: %5").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.apiKey.last(4), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString(), message));
            });
            QObject::connect(&brokerAccountDetails->privateSpotWebSocket.reconnectTimer, &QTimer::timeout, this, [=, this]() {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                openPrivateStream(brokerAccountSptr->environment, brokerAccountSptr->credentials, MarketType::Spot);
            });
        };
        initializeForSpot();
        managedBrokerAccounts[environment].insert(credentials, brokerAccountDetails);
    }
    return managedBrokerAccounts[environment][credentials];
}

void BingX::prepareAndSendAPIRequest(QObject *requester, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, QString requestDisplayName, quint32 weightCount, QString apiRESTRequestEndpoint, HTTPRequestType::HTTPRequestTypeEnum apiRESTHTTPRequestType, QString apiWebSocketRequestMethod, QMap<QString, QString> parameters, BrokerAPIRequestSecurityType::BrokerAPIRequestSecurityTypeEnum requestSecurityType, std::function<void (int, QJsonObject, QJsonDocument)> responseHandler, QSharedPointer<BrokerAccountDetails> associatedBrokerAccount, quint32 orderRateCount, int timeout)
{
    QWeakPointer<BrokerAccountDetails> associatedBrokerAccountWeakPtr {associatedBrokerAccount};
    auto auxiliaryResponseHandler = [=, this](QUrl endpointUrl, int statusCode, QJsonObject errorObject, QJsonDocument response, QHash<int, QPair<quint32, quint32> > returnedWeightRateLimits, QHash<int, QPair<quint32, quint32> > returnedOrderRateLimits) {
        auto associatedBrokerAccountSptr = associatedBrokerAccountWeakPtr.lock();
        if(!associatedBrokerAccountSptr)
            return;
        if(!processRequestAPIResponseHeaders(endpointUrl, environment, market, statusCode, errorObject, response, returnedWeightRateLimits, associatedBrokerAccountSptr, returnedOrderRateLimits))
        {
            return;
        }
        responseHandler(statusCode, errorObject, response);
    };
    sendAPIRequest(requester, environment, market, requestDisplayName, weightCount, apiRESTRequestEndpoint, apiRESTHTTPRequestType, apiWebSocketRequestMethod, parameters, requestSecurityType, auxiliaryResponseHandler, associatedBrokerAccount, orderRateCount, timeout);
}

void BingX::sendAPIRequest(QObject *requester, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, QString requestDisplayName, quint32 weightCount, QString apiRESTRequestEndpoint, HTTPRequestType::HTTPRequestTypeEnum apiRESTHTTPRequestType, QString apiWebSocketRequestMethod, QMap<QString, QString> parameters, BrokerAPIRequestSecurityType::BrokerAPIRequestSecurityTypeEnum requestSecurityType, std::function<void (QUrl, int, QJsonObject, QJsonDocument, QHash<int, QPair<quint32, quint32> >, QHash<int, QPair<quint32, quint32> >)> responseHandler, QSharedPointer<BrokerAccountDetails> associatedBrokerAccount, quint32 orderRateCount, int timeout)
{
    QString requestID = fetchUniqueID();
    requestManager.addRequest(requestID, responseHandler, timeout);
    if(requester != nullptr)
    {
        QObject::connect(requester, &QObject::destroyed, this, [=, this]() {
            requestManager.removeRequest(requestID);
        });
    }

    auto &chosenRESTEndpoint = restEndpoints[environment][market];
    QNetworkRequest request;
    QUrl requestUrl {chosenRESTEndpoint.url};
    requestUrl.setPath(requestUrl.path().append(apiRESTRequestEndpoint));
    QUrlQuery urlQuery;
    {
        QMapIterator<QString, QString> i(parameters);
        while(i.hasNext())
        {
            i.next();
            auto &paramName = i.key();
            auto &paramValue = i.value();
            urlQuery.addQueryItem(paramName, QUrl::toPercentEncoding(paramValue));
        }
    }
    if(requestSecurityType != BrokerAPIRequestSecurityType::NONE)
    {
        if(!associatedBrokerAccount)
            return;
        request.setRawHeader("X-BX-APIKEY", associatedBrokerAccount->credentials.apiKey);
    }
    if(requestSecurityType == BrokerAPIRequestSecurityType::PRIVATE)
    {
        urlQuery.addQueryItem("timestamp", QStringLiteral("%1").arg(QDateTime::currentMSecsSinceEpoch()));
        QByteArray requestBody = urlQuery.query().toUtf8();
        QByteArray &secretKey = associatedBrokerAccount->credentials.secretKey;
        QByteArray signature = QMessageAuthenticationCode::hash(requestBody, secretKey, QCryptographicHash::Sha256).toHex();
        urlQuery.addQueryItem("signature", signature);
    }
    requestUrl.setQuery(urlQuery);
    request.setUrl(requestUrl);
    // make async request
    QNetworkReply *reply;
    switch (apiRESTHTTPRequestType) {
    case HTTPRequestType::GET:
        reply = networkAccessManager.get(request);
        break;
    case HTTPRequestType::POST:
        reply = networkAccessManager.post(request, QByteArray());
        break;
    case HTTPRequestType::PUT:
        reply = networkAccessManager.put(request, QByteArray());
        break;
    default:
        return;
    }
    QObject::connect(reply, &QNetworkReply::errorOccurred, this, [=, this](QNetworkReply::NetworkError code) {
        reply->deleteLater();
        recordLog(Logger::Yellow, Logger::Infrastructural, QStringLiteral("Request %1 failed on network reply with code %2: %3").arg(requestDisplayName).arg(code).arg(reply->errorString()));
        requestManager.removeRequest(requestID);
    });
    QObject::connect(reply, &QNetworkReply::finished, this, [=, this]() {
        reply->deleteLater();
        if(reply->error() != QNetworkReply::NoError)
            return;
        QVariant statusCodeVariant = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
        if(!statusCodeVariant.isValid())
        {
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Request %1 network reply doesn't have http return code data").arg(requestDisplayName));
            return;
        }
        int statusCode;
        statusCode = statusCodeVariant.toInt();
        QJsonObject errorObject;
        QJsonDocument response = QJsonDocument::fromJson(reply->readAll());
        if(statusCode != 200)
        {
            errorObject = response.object();
        }
        QHash<int, QPair<quint32, quint32> > returnedWeightRateLimits;
        QHash<int, QPair<quint32, quint32> > returnedOrderRateLimits;
        requestManager.handleResponse(chosenRESTEndpoint.url, requestID, statusCode, errorObject, response, returnedWeightRateLimits, returnedOrderRateLimits);
    });
    recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Routed request %1 in environment %2 and market %3 through REST %4 with latency %5").arg(requestDisplayName, BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), chosenRESTEndpoint.url.toDisplayString()).arg(chosenRESTEndpoint.latencyMS));
}

bool BingX::processRequestAPIResponseHeaders(QUrl endpointUrl, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, int statusCode, QJsonObject errorObject, QJsonDocument response, QHash<int, QPair<quint32, quint32> > returnedWeightRateLimits, QSharedPointer<BrokerAccountDetails> associatedBrokerAccount, QHash<int, QPair<quint32, quint32> > returnedOrderRateLimits)
{
    bool progressToHandlingResponse {false};
    // indicates a successful response
    if(statusCode >= 200 && statusCode <= 299)
    {
        progressToHandlingResponse = true;
    }
    // your request failed, see error for the reason
    else if(statusCode >= 400 && statusCode <= 499)
    {
        recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("%1 received HTTP status code %2. message: %3").arg(endpointUrl.toDisplayString()).arg(statusCode).arg(response.toJson()));
        progressToHandlingResponse = true;
    }
    else if(statusCode >= 500 && statusCode <= 599)
    {
        recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("%1 received status code %2: Internal broker error. message: %3").arg(endpointUrl.toDisplayString()).arg(statusCode).arg(response.toJson()));
        progressToHandlingResponse = false;
    }
    else
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("%1 unknown status code of %2. message: %3").arg(endpointUrl.toDisplayString()).arg(statusCode).arg(response.toJson()));
        progressToHandlingResponse = false;
    }
    return progressToHandlingResponse;
}
