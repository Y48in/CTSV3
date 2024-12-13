#include "coinex.h"
#include "ICandleHistoryDigest.h"

CoinEx::CoinEx()
{
    fillTimeframeStringToEnumHash();

    BrokerEndpoint endpoint;
    {
        auto initForMarket = [&](MarketType::MarketTypeEnum market) {
            endpoint.environment = BrokerEnvironment::MainNet;
            endpoint.market = market;
            endpoint.url = QUrl {"https://api.coinex.com/v2"};
            restEndpoints[endpoint.environment][endpoint.market] = endpoint;
        };
        initForMarket(MarketType::Spot);
        initForMarket(MarketType::Futures);
    }
    {
        auto initForMarket = [&](MarketType::MarketTypeEnum market, QUrl url) {
            endpoint.environment = BrokerEnvironment::MainNet;
            endpoint.market = market;
            endpoint.url = url;
            publicWebSocketStreamEndpoints[endpoint.environment][endpoint.market] = endpoint;
            initializeNewPublicStreamEndpoint(endpoint.environment, endpoint.market);
        };
        initForMarket(MarketType::Spot, QUrl("wss://socket.coinex.com/v2/spot"));
        initForMarket(MarketType::Futures, QUrl("wss://socket.coinex.com/v2/futures"));
    }
    {
        auto initForMarket = [&](MarketType::MarketTypeEnum market, QUrl url) {
            endpoint.environment = BrokerEnvironment::MainNet;
            endpoint.market = market;
            endpoint.url = url;
            privateWebSocketStreamEndpoints[endpoint.environment][endpoint.market] = endpoint;
        };
        initForMarket(MarketType::Spot, QUrl("wss://socket.coinex.com/v2/spot"));
        initForMarket(MarketType::Futures, QUrl("wss://socket.coinex.com/v2/futures"));
    }
}


BrokerType::BrokerTypeEnum CoinEx::brokerType() const
{
    return BrokerType::CoinEx;
}

void CoinEx::requestCandleData(QObject *recipientContext, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, QDateTime startTime, QDateTime endTime, quint32 limit)
{
    Q_UNUSED(startTime)
    Q_UNUSED(endTime)
    if(!checkAndConsumeIPRateLimit(1))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 called requestCandleData for pair %3 timeframe %4, from time %5 to %6, limit %7. BUT rate limit reached. Aborted.").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe), startTime.toString("yyyy-MM-dd_hh:mm:ss.z"), endTime.toString("yyyy-MM-dd_hh:mm:ss.z")).arg(limit));
        return;
    }
    auto responseHandler = [=, this](int statusCode, QJsonObject errorObject, QJsonDocument response) {
        // indicates a successful response
        if(statusCode == 200)
        {
            recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 received requestCandleData for pair %3 timeframe %4, from time %5 to %6, limit %7").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe), startTime.toString("yyyy-MM-dd_hh:mm:ss.z"), endTime.toString("yyyy-MM-dd_hh:mm:ss.z")).arg(limit));
            QJsonObject responseObject = response.object();
            QJsonArray dataArray = responseObject.value("data").toArray();
            QMap<QDateTime, CandleData> result;
            for(const auto &entry : std::as_const(dataArray))
            {
                QJsonObject klineObj = entry.toObject();
                CandleData candleData;
                candleData.candleOpenTime = QDateTime::fromMSecsSinceEpoch(klineObj.value("created_at").toVariant().toLongLong());
                candleData.openPrice = klineObj.value("open").toVariant().toDouble();
                candleData.highestPrice = klineObj.value("high").toVariant().toDouble();
                candleData.lowestPrice = klineObj.value("low").toVariant().toDouble();
                candleData.closePrice = klineObj.value("close").toVariant().toDouble();
                candleData.baseVolume = klineObj.value("volume").toVariant().toDouble();
                candleData.quoteVolume = klineObj.value("value").toVariant().toDouble();
                result.insert(candleData.candleOpenTime, candleData);
            }
            if(result.isEmpty())
                return;
            //     qDebug().noquote() << response.toJson();
            if(candleSubscriptions[environment][market].contains(candleID))
            {
                auto newCandleDataReport = QSharedPointer<CandleData>::create();
                *newCandleDataReport = result.last();
                emit newCandle(environment, market, candleID, newCandleDataReport);
                auto currentDateTime = QDateTime::currentDateTime();
                auto nextRequestTimeMs = currentDateTime.msecsTo(newCandleDataReport->candleOpenTime.addMSecs(Timeframe::getCandleIntervalMS(candleID.timeframe)));
                if(nextRequestTimeMs <= 0)
                    return;
                candleSubscriptionEmulatorTimers[environment][market][candleID]->start(std::min(Timeframe::getCandleIntervalMS(Timeframe::Day1), nextRequestTimeMs));
            }
            if(recipientContext == nullptr)
                return;
            auto digestObjectRawPtr = dynamic_cast<ICandleHistoryDigest *>(recipientContext);
            if(!digestObjectRawPtr)
                return;
            digestObjectRawPtr->candleHistoryDataReceived(candleID, result);
        }
        else
        {
            int errorCode = errorObject.value("code").toVariant().toInt();
            QString errorDescription = errorObject.value("message").toVariant().toString();
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 requestCandleData received status %3: request failed with error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)).arg(statusCode).arg(errorCode).arg(errorDescription));
        }
    };
    QMap<QString, QString> parameters;
    parameters.insert("market", getSymbol(candleID.tradingPair));
    QString timeframeString;
    switch (candleID.timeframe) {
    case Timeframe::Min1: timeframeString = "1min"; break;
    case Timeframe::Min3: timeframeString = "3min"; break;
    case Timeframe::Min5: timeframeString = "5min"; break;
    case Timeframe::Min15: timeframeString = "15min"; break;
    case Timeframe::Min30: timeframeString = "30min"; break;
    case Timeframe::Hour1: timeframeString = "1hour"; break;
    case Timeframe::Hour2: timeframeString = "2hour"; break;
    case Timeframe::Hour4: timeframeString = "4hour"; break;
    case Timeframe::Hour6: timeframeString = "6hour"; break;
    case Timeframe::Hour12: timeframeString = "12hour"; break;
    case Timeframe::Day1: timeframeString = "1day"; break;
    case Timeframe::Day3: timeframeString = "3day"; break;
    case Timeframe::Week1: timeframeString = "1week"; break;
    default:
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 called requestCandleData for pair %3 with unsupported timeframe %4, from time %5 to %6, limit %7").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe), startTime.toString("yyyy-MM-dd_hh:mm:ss.z"), endTime.toString("yyyy-MM-dd_hh:mm:ss.z")).arg(limit));
        return;
    }
    parameters.insert("period", timeframeString);
    if(limit != 0)
        parameters.insert("limit", QStringLiteral("%1").arg(std::min(limit, quint32(1000))));
    recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 called requestCandleData for pair %3 timeframe %4, from time %5 to %6, limit %7").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe), startTime.toString("yyyy-MM-dd_hh:mm:ss.z"), endTime.toString("yyyy-MM-dd_hh:mm:ss.z")).arg(limit));
    prepareAndSendAPIRequest(recipientContext, environment, market, "requestCandleData", QStringLiteral("/%1/kline").arg(market == MarketType::Spot ? "spot" : "futures"), HTTPRequestType::GET, "", parameters, BrokerAPIRequestSecurityType::NONE, responseHandler);
}

quint32 CoinEx::candleDataRequestBatchMax(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market)
{
    Q_UNUSED(environment)
    Q_UNUSED(market)
    return 1000;
}

double CoinEx::takerFee(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market)
{
    switch (market) {
    case MarketType::Spot: return 0.002;
    default:
        return 0;
    }
}

void CoinEx::openPrivateStream(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market)
{
    recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 account %2 market %3 called openPrivateStream").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)));
    // return if socket is not in disconnected state
    auto &brokerAccountObject = createAndReturnBrokerAccountObject(environment, credentials);
    auto &privateStreamPack = brokerAccountObject->privateStreams[market];
    auto &privateStream = privateStreamPack->webSocket;
    if(privateStream.webSocketConnection.state() != QAbstractSocket::UnconnectedState)
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 account %2 market %3 called openPrivateStream but it is not in disconnected state. returning.").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)));
        return;
    }
    privateStream.webSocketConnection.open(privateStream.url);
    privateStreamPack->streamRequired = true;
    privateStream.reconnectTimer.start();
}

void CoinEx::getPairInfos(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market)
{
    if(!checkAndConsumeIPRateLimit(1))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 called getPairInfos, but rate limit reached. Aborted.").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)));
        return;
    }
    auto responseHandler = [=, this](int statusCode, QJsonObject errorObject, QJsonDocument response) {
        // indicates a successful response
        if(statusCode == 200)
        {
            recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 received getPairInfos").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)));
            QJsonObject responseObject = response.object();
            QJsonArray dataArray = responseObject.value("data").toArray();
            for(const auto &entry : std::as_const(dataArray))
            {
                // TODO: complete
            }
        }
        else
        {
            int errorCode = errorObject.value("code").toVariant().toInt();
            QString errorDescription = errorObject.value("message").toVariant().toString();
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 getPairInfos received status %3: request failed with error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)).arg(statusCode).arg(errorCode).arg(errorDescription));
        }
    };
    QMap<QString, QString> parameters;
    recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 called getPairInfos").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)));
    prepareAndSendAPIRequest(static_cast<QObject *>(this), environment, market, "requestCandleData", QStringLiteral("/%1/market").arg(market == MarketType::Spot ? "spot" : "futures"), HTTPRequestType::GET, "", parameters, BrokerAPIRequestSecurityType::NONE, responseHandler);
}

void CoinEx::subscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(tradeSubscriptions[environment][market].contains(pair))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 subscribeTrades for pair %3 called but it is already subscribed").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), pair.toString()));
        return;
    }
    tradeSubscriptions[environment][market].insert(pair);
    auto &endpoint = publicWebSocketStreams[environment][market].streamsHash.begin().value();
    endpoint->tradeSubscriptionDetails.subscriptionsRequired.insert(pair);
    endpoint->tradeSubscriptionDetails.unsubscriptionsRequired.remove(pair);
    if(endpoint->webSocketConnection.state() != QAbstractSocket::ConnectedState)
    {
        return;
    }
    checkPublicStreamAllUnsubscriptionsFinished(endpoint);
    if(!endpoint->subscriptionTimer.isActive())
    {
        endpoint->subscriptionTimer.start();
        attemptPublicStreamSubscriptions(endpoint);
    }
}

void CoinEx::unSubscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(!tradeSubscriptions[environment][market].contains(pair))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 unSubscribeTrades for pair %3 called but it is already unsubscribed").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), pair.toString()));
        return;
    }
    tradeSubscriptions[environment][market].remove(pair);
    auto &endpoint = publicWebSocketStreams[environment][market].streamsHash.begin().value();
    endpoint->tradeSubscriptionDetails.unsubscriptionsRequired.insert(pair);
    endpoint->tradeSubscriptionDetails.subscriptionsRequired.remove(pair);
    if(endpoint->webSocketConnection.state() != QAbstractSocket::ConnectedState)
    {
        return;
    }
    checkPublicStreamAllSubscriptionsFinished(endpoint);
    if(!endpoint->unsubscriptionTimer.isActive())
    {
        endpoint->unsubscriptionTimer.start();
        attemptPublicStreamUnsubscriptions(endpoint);
    }
}

void CoinEx::subscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID)
{
    if(candleSubscriptions[environment][market].contains(candleID))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 subscribeCandles for pair %3 timeframe %4 called but it is already subscribed").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)));
        return;
    }
    candleSubscriptions[environment][market].insert(candleID);
    QTimer *newTimer = new QTimer;
    candleSubscriptionEmulatorTimers[environment][market][candleID].reset(newTimer);
    auto requestLambda = [=, this]() {
        requestCandleData(nullptr, environment, market, candleID, QDateTime(), QDateTime(), 1);
        newTimer->start(3000);
    };
    QObject::connect(newTimer, &QTimer::timeout, this, [=, this]() {
        requestLambda();
    });
    requestLambda();
    recordLog(Logger::Green, Logger::Operational, QStringLiteral("Environment %1 market %2 subscribed to candles for pair %3 timeframe %4").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)));
}

void CoinEx::unSubscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID)
{
    if(!candleSubscriptions[environment][market].contains(candleID))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 unSubscribeCandles for pair %3 timeframe %4 called but it is already unsubscribed").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)));
        return;
    }
    candleSubscriptions[environment][market].remove(candleID);
    candleSubscriptionEmulatorTimers[environment][market].remove(candleID);
    recordLog(Logger::Green, Logger::Operational, QStringLiteral("Environment %1 market %2 unsubscribed from candles for pair %3 timeframe %4").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)));
}

void CoinEx::fetchAllBalances(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market)
{
    if(!checkAndConsumeIPRateLimit(1))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 called fetchAllBalances, but rate limit reached. Aborted.").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)));
        return;
    }
    auto responseHandler = [=, this](int statusCode, QJsonObject errorObject, QJsonDocument response) {
        // indicates a successful response
        if(statusCode == 200)
        {
            recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 received assets successfully: \n%4").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market), QJsonDocument {balancesArray}.toJson()));
            // TODO: complete
        }
        else
        {
            int errorCode = errorObject.value("code").toVariant().toInt();
            QString errorDescription = errorObject.value("message").toVariant().toString();
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 fetchAllBalances received status %4: request failed with error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)).arg(statusCode).arg(errorCode).arg(errorDescription));
        }
    };
    QMap<QString, QString> parameters;
    recordLog(Logger::Green, Logger::Operational, QStringLiteral("Environment %1 account %2 market %3 called fetchAllBalances").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)));
    prepareAndSendAPIRequest(static_cast<QObject *>(this), environment, market, "fetchAllBalances", QStringLiteral("/assets/%1/balance").arg(market == MarketType::Spot ? "spot" : "futures"), HTTPRequestType::GET, "", parameters, BrokerAPIRequestSecurityType::PRIVATE, responseHandler);
}

QSharedPointer<CoinEx::BrokerAccountDetails> &CoinEx::createAndReturnBrokerAccountObject(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials)
{
    if(!managedBrokerAccounts[environment].contains(credentials))
    {
        QSharedPointer<BrokerAccountDetails> brokerAccountDetails {new BrokerAccountDetails};
        brokerAccountDetails->credentials = credentials;
        brokerAccountDetails->environment = environment;
        auto initializeForMarket = [=, this](MarketType::MarketTypeEnum market) {
            auto &privateStreamPack = brokerAccountDetails->privateStreams[market];
            privateStreamPack.reset(new PrivateStreamPack);
            auto &privateStream = privateStreamPack->webSocket;
            privateStream.environment = environment;
            privateStream.market = market;
            privateStream.url = privateWebSocketStreamEndpoints[environment][market].url;
            privateStream.reconnectTimer.setInterval(3000);
            privateStream.signTimer.setInterval(3000);
            QWeakPointer<BrokerAccountDetails> brokerAccountWeakPtr = brokerAccountDetails;
            QObject::connect(&privateStream.signTimer, &QTimer::timeout, this, [=, this]() {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                auto &privateStream = privateStreamPack->webSocket;
                QHash<QString, QString> params;
                params["method"] = "server.sign";
                QJsonObject paramsJSObj;
                paramsJSObj.insert("access_id", QString::fromUtf8(credentials.apiKey));
                paramsJSObj.insert("signed_str", QString::fromUtf8(credentials.secretKey));
                paramsJSObj.insert("timestamp", QDateTime::currentMSecsSinceEpoch());
                params["params"] = QString::fromUtf8(QJsonDocument(paramsJSObj).toJson(QJsonDocument::Compact));
                auto responseHandler = [=, this](const QJsonDocument &response) {
                    auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                    if(!brokerAccountSptr)
                        return;
                    auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                    auto &privateStream = privateStreamPack->webSocket;
                    privateStream.signTimer.stop();
                    QJsonObject responseObject = response.object();
                    int code = responseObject.value("code").toVariant().toInt();
                    if(code == 0)
                    {
                        recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 ws sign successful").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(market), privateStream.url.toDisplayString()));
                        // fetch all balances upon connection/reconnection
                        fetchAllBalances(environment, credentials, market);
                        // subscribe to all private streams
                        QHash<QString, QString> params;
                        QJsonObject paramsJSObj;
                        QJsonArray marketListJSArray;
                        paramsJSObj.insert("market_list", QString::fromUtf8(QJsonDocument(marketListJSArray).toJson(QJsonDocument::Compact)));
                        params["params"] = QString::fromUtf8(QJsonDocument(paramsJSObj).toJson(QJsonDocument::Compact));
                        // subscribe to new orders
                        {
                            params["method"] = "order.subscribe";
                            auto responseHandler = [=, this](const QJsonDocument &response) {
                                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                                if(!brokerAccountSptr)
                                    return;
                                auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                                auto &privateStream = privateStreamPack->webSocket;
                                QJsonObject responseObject = response.object();
                                int code = responseObject.value("code").toVariant().toInt();
                                if(code == 0)
                                {
                                    recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 subscription to new orders successful").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(market), privateStream.url.toDisplayString()));
                                }
                                else
                                {
                                    QString errorDescription = responseObject.value("message").toVariant().toString();
                                    recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 subscription to new orders failed: Error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)).arg(code).arg(errorDescription));
                                }
                            };
                            sendWebSocketRequest(params, responseHandler, privateStream);
                        }
                        // subscribe to order executions
                        {
                            params["method"] = "user_deals.subscribe";
                            auto responseHandler = [=, this](const QJsonDocument &response) {
                                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                                if(!brokerAccountSptr)
                                    return;
                                auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                                auto &privateStream = privateStreamPack->webSocket;
                                QJsonObject responseObject = response.object();
                                int code = responseObject.value("code").toVariant().toInt();
                                if(code == 0)
                                {
                                    recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 subscription to order executions successful").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(market), privateStream.url.toDisplayString()));
                                }
                                else
                                {
                                    QString errorDescription = responseObject.value("message").toVariant().toString();
                                    recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 subscription to order executions failed: Error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)).arg(code).arg(errorDescription));
                                }
                            };
                            sendWebSocketRequest(params, responseHandler, privateStream);
                        }
                        if(market == MarketType::Futures)
                        {
                            // subscribe to user positions
                            params["method"] = "position.subscribe";
                            auto responseHandler = [=, this](const QJsonDocument &response) {
                                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                                if(!brokerAccountSptr)
                                    return;
                                auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                                auto &privateStream = privateStreamPack->webSocket;
                                QJsonObject responseObject = response.object();
                                int code = responseObject.value("code").toVariant().toInt();
                                if(code == 0)
                                {
                                    recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 subscription to positions successful").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(market), privateStream.url.toDisplayString()));
                                }
                                else
                                {
                                    QString errorDescription = responseObject.value("message").toVariant().toString();
                                    recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 subscription to positions failed: Error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)).arg(code).arg(errorDescription));
                                }
                            };
                            sendWebSocketRequest(params, responseHandler, privateStream);
                        }
                    }
                    else
                    {
                        QString errorDescription = responseObject.value("message").toVariant().toString();
                        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 ws sign failed: Error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)).arg(code).arg(errorDescription));
                    }
                };
                sendWebSocketRequest(params, responseHandler, privateStream);
            });
            QObject::connect(&privateStream.webSocketConnection, &QWebSocket::disconnected, this, [=, this]() {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                auto &privateStream = privateStreamPack->webSocket;
                recordLog(Logger::Yellow, Logger::Infrastructural, QStringLiteral("Environment %1 account %2 market %3 private stream %4 disconnected").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(market), privateStream.url.toDisplayString()));
                privateStream.signTimer.stop();
                if(!privateStreamPack->streamRequired)
                    return;
                privateStream.reconnectTimer.start();
            });
            QObject::connect(&privateStream.webSocketConnection, &QWebSocket::pong, this, [=, this](quint64 elapsedTime, const QByteArray &payload) {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                auto &privateStream = privateStreamPack->webSocket;
                recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 pong received: %5ms").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(market), privateStream.url.toDisplayString()).arg(elapsedTime));
                privateStream.latencyMS = elapsedTime;
            });
            QObject::connect(&privateStream.webSocketConnection, &QWebSocket::errorOccurred, this, [=, this](QAbstractSocket::SocketError error) {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                auto &privateStream = privateStreamPack->webSocket;
                recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(market), privateStream.url.toDisplayString()).arg(error).arg(privateStream.webSocketConnection.errorString()));
            });
            QObject::connect(&privateStream.webSocketConnection, &QWebSocket::connected, this, [=, this]() {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                auto &privateStream = privateStreamPack->webSocket;
                recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 connected").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(market), privateStream.url.toDisplayString()));
                privateStream.reconnectTimer.stop();
                privateStream.signTimer.start();
            });
            QObject::connect(&privateStream.webSocketConnection, &QWebSocket::binaryMessageReceived, this, [=, this](const QByteArray &message) {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                auto &privateStream = privateStreamPack->webSocket;
                handleSpotPrivateStreamBinaryMessageReceived(brokerAccountSptr, message);
            });
            QObject::connect(&privateStream.webSocketConnection, &QWebSocket::textMessageReceived, this, [&](const QString &message) {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                auto &privateStream = privateStreamPack->webSocket;
                recordLog(Logger::Green, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 private stream %4 text message received: %5").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(market), privateStream.url.toDisplayString(), message));
            });
            QObject::connect(&privateStream.reconnectTimer, &QTimer::timeout, this, [=, this]() {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                auto &privateStreamPack = brokerAccountSptr->privateStreams[market];
                auto &privateStream = privateStreamPack->webSocket;
                openPrivateStream(brokerAccountSptr->environment, brokerAccountSptr->credentials, market);
            });
        };
        initializeForMarket(MarketType::Spot);
        initializeForMarket(MarketType::Futures);
        managedBrokerAccounts[environment].insert(credentials, brokerAccountDetails);
    }
    return managedBrokerAccounts[environment][credentials];
}

QUuid CoinEx::initializeNewPublicStreamEndpoint(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market)
{
    auto newID = getUniquePublicWSID(environment, market);
    auto &endpointSptr = publicWebSocketStreams[environment][market].streamsHash[newID];
    endpointSptr.reset(new WebSocketPublicDataStreamEndpoint);
    endpointSptr->url = publicWebSocketStreamEndpoints[environment][market].url;
    endpointSptr->environment = environment;
    endpointSptr->market = market;
    endpointSptr->reconnectTimer.setInterval(10000);
    endpointSptr->reconnectTimer.start();
    endpointSptr->messageRateLimit.reset(new RateLimit {webSocketStreamMessageLimitIntervalMS, webSocketStreamMessageLimitAmount});
    endpointSptr->subscriptionTimer.setInterval(webSocketStreamMessageLimitIntervalMS);
    auto &idsSortedBySubscriptionCount = publicWebSocketStreams[environment][market].idsSortedBySubscriptionCount;
    idsSortedBySubscriptionCount[0].insert(newID);
    QObject::connect(&endpointSptr->subscriptionTimer, &QTimer::timeout, this, [=, this]() {
        auto &endpointSptr = publicWebSocketStreams[environment][market].streamsHash[newID];
        attemptPublicStreamSubscriptions(endpointSptr);
    });
    endpointSptr->unsubscriptionTimer.setInterval(webSocketStreamMessageLimitIntervalMS);
    QObject::connect(&endpointSptr->unsubscriptionTimer, &QTimer::timeout, this, [=, this]() {
        auto &endpointSptr = publicWebSocketStreams[environment][market].streamsHash[newID];
        attemptPublicStreamUnsubscriptions(endpointSptr);
    });
    auto openWebSocket = [=, this]() {
        auto &endpointSptr = publicWebSocketStreams[environment][market].streamsHash[newID];
        auto &webSocket = endpointSptr->webSocketConnection;
        if(webSocket.state() != QAbstractSocket::UnconnectedState)
            return;
        recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 public stream %3 automatically attempting connection...").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment),MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString()));
        webSocket.open(endpointSptr->url);
    };
    QObject::connect(&endpointSptr->reconnectTimer, &QTimer::timeout, this, [=, this]() {
        openWebSocket();
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::pong, this, [=, this](quint64 elapsedTime, const QByteArray &payload) {
        auto &endpointSptr = publicWebSocketStreams[environment][market].streamsHash[newID];
        recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 pong received: %4ms").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString()).arg(elapsedTime));
        endpointSptr->latencyMS = elapsedTime;
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::errorOccurred, this, [=, this](QAbstractSocket::SocketError error) {
        auto &endpointSptr = publicWebSocketStreams[environment][market].streamsHash[newID];
        recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString()).arg(error).arg(endpointSptr->webSocketConnection.errorString()));
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::disconnected, this, [=, this]() {
        auto &endpointSptr = publicWebSocketStreams[environment][market].streamsHash[newID];
        recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 disconnected. reconnecting...").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString()));
        endpointSptr->reconnectTimer.start();
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::connected, this, [=, this]() {
        auto &endpointSptr = publicWebSocketStreams[environment][market].streamsHash[newID];
        endpointSptr->reconnectTimer.stop();
        recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 connected").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment),MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString()));
        endpointSptr->subscriptionTimer.start();
        attemptPublicStreamSubscriptions(endpointSptr);
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::textMessageReceived, this, [=, this](const QString &message) {
        auto &endpointSptr = publicWebSocketStreams[environment][market].streamsHash[newID];
        recordLog(Logger::Green, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 public stream %3 text message received: %4").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString(), message));
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::binaryMessageReceived, this, [=, this](const QByteArray &message) {
        auto &endpointSptr = publicWebSocketStreams[environment][market].streamsHash[newID];
        handleSpotPublicStreamBinaryMessageReceived(*endpointSptr, message);
    });
    openWebSocket();
}

void CoinEx::attemptPublicStreamSubscriptions(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr)
{
    QWeakPointer<WebSocketPublicDataStreamEndpoint> endpointWeakPtr {endpointSptr};
    auto market = endpointSptr->market;
    // attempt trade subscriptions
    if(!endpointSptr->tradeSubscriptionDetails.subscriptionsRequired.isEmpty())
    {
        auto &rateLimit = endpointSptr->messageRateLimit;
        if(!rateLimit->canUseLimit(1))
            return;
        rateLimit->useLimit(1);
        QHash<QString, QString> params;
        params["method"] = "deals.subscribe";
        QJsonObject paramsJSObj;
        QJsonArray marketListJSArray;
        auto requiredSubs = endpointSptr->tradeSubscriptionDetails.subscriptionsRequired;
        for(const auto &pair : requiredSubs)
        {
            marketListJSArray.append(QStringLiteral("%1%2").arg(pair.baseCurrency.nameString, pair.quoteCurrency.nameString));
        }
        paramsJSObj.insert("market_list", QString::fromUtf8(QJsonDocument(marketListJSArray).toJson(QJsonDocument::Compact)));
        params["params"] = QString::fromUtf8(QJsonDocument(paramsJSObj).toJson(QJsonDocument::Compact));
        auto responseHandler = [=, this](const QJsonDocument &response) {
            auto endpointSptr = endpointWeakPtr.lock();
            if(!endpointSptr)
                return;
            QJsonObject responseObject = response.object();
            int code = responseObject.value("code").toVariant().toInt();
            if(code == 0)
            {
                recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 subscription to trades for pairs %4 successful").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString(), QJsonDocument(marketListJSArray).toJson(QJsonDocument::Compact)));
                for(const auto &pair : requiredSubs)
                {
                    endpointSptr->tradeSubscriptionDetails.subscriptionsRequired.remove(pair);
                    endpointSptr->tradeSubscriptionDetails.subscribedOnes.insert(pair);
                }
                checkPublicStreamAllSubscriptionsFinished(endpointSptr);
            }
            else
            {
                QString errorDescription = responseObject.value("msg").toVariant().toString();
                recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 public stream %3 subscription to trades for pairs failed: Error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString()).arg(code).arg(errorDescription));
            }
        };
        recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 public stream %3 subscribing to trades for pairs %4").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString(), QJsonDocument(marketListJSArray).toJson(QJsonDocument::Compact)));
        sendWebSocketRequest(params, responseHandler, *endpointSptr);
    }
}

void CoinEx::attemptPublicStreamUnsubscriptions(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr)
{
    QWeakPointer<WebSocketPublicDataStreamEndpoint> endpointWeakPtr {endpointSptr};
    auto market = endpointSptr->market;
    // attempt trade unsubscriptions
    if(!endpointSptr->tradeSubscriptionDetails.subscriptionsRequired.isEmpty())
    {
        auto &rateLimit = endpointSptr->messageRateLimit;
        if(!rateLimit->canUseLimit(1))
            return;
        rateLimit->useLimit(1);
        QHash<QString, QString> params;
        params["method"] = "deals.unsubscribe";
        QJsonObject paramsJSObj;
        QJsonArray marketListJSArray;
        auto requiredUnsubs = endpointSptr->tradeSubscriptionDetails.unsubscriptionsRequired;
        for(const auto &pair : requiredUnsubs)
        {
            marketListJSArray.append(QStringLiteral("%1%2").arg(pair.baseCurrency.nameString, pair.quoteCurrency.nameString));
        }
        paramsJSObj.insert("market_list", QString::fromUtf8(QJsonDocument(marketListJSArray).toJson(QJsonDocument::Compact)));
        params["params"] = QString::fromUtf8(QJsonDocument(paramsJSObj).toJson(QJsonDocument::Compact));
        auto responseHandler = [=, this](const QJsonDocument &response) {
            auto endpointSptr = endpointWeakPtr.lock();
            if(!endpointSptr)
                return;
            QJsonObject responseObject = response.object();
            int code = responseObject.value("code").toVariant().toInt();
            if(code == 0)
            {
                recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 unsubscription from trades for pairs %4 successful").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString(), QJsonDocument(marketListJSArray).toJson(QJsonDocument::Compact)));
                for(const auto &pair : requiredUnsubs)
                {
                    endpointSptr->tradeSubscriptionDetails.unsubscriptionsRequired.remove(pair);
                    endpointSptr->tradeSubscriptionDetails.subscribedOnes.remove(pair);
                }
                checkPublicStreamAllUnsubscriptionsFinished(endpointSptr);
            }
            else
            {
                QString errorDescription = responseObject.value("msg").toVariant().toString();
                recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 public stream %3 unsubscription from trades for pairs failed: Error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString()).arg(code).arg(errorDescription));
            }
        };
        recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 public stream %3 unsubscribing from trades for pairs %4").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString(), QJsonDocument(marketListJSArray).toJson(QJsonDocument::Compact)));
        sendWebSocketRequest(params, responseHandler, *endpointSptr);
    }
}

void CoinEx::checkPublicStreamAllSubscriptionsFinished(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr)
{
    if(!endpointSptr->tradeSubscriptionDetails.subscriptionsRequired.isEmpty())
        return;
    endpointSptr->subscriptionTimer.stop();
}

void CoinEx::checkPublicStreamAllUnsubscriptionsFinished(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr)
{
    if(!endpointSptr->tradeSubscriptionDetails.unsubscriptionsRequired.isEmpty())
        return;
    endpointSptr->unsubscriptionTimer.stop();
}

void CoinEx::fillTimeframeStringToEnumHash()
{
    timeframeStringToEnumHash["1min"] = Timeframe::Min1;
    timeframeStringToEnumHash["3min"] = Timeframe::Min3;
    timeframeStringToEnumHash["5min"] = Timeframe::Min5;
    timeframeStringToEnumHash["15min"] = Timeframe::Min15;
    timeframeStringToEnumHash["30min"] = Timeframe::Min30;
    timeframeStringToEnumHash["1hour"] = Timeframe::Hour1;
    timeframeStringToEnumHash["2hour"] = Timeframe::Hour2;
    timeframeStringToEnumHash["4hour"] = Timeframe::Hour4;
    timeframeStringToEnumHash["6hour"] = Timeframe::Hour6;
    timeframeStringToEnumHash["12hour"] = Timeframe::Hour12;
    timeframeStringToEnumHash["1day"] = Timeframe::Day1;
    timeframeStringToEnumHash["3day"] = Timeframe::Day3;
    timeframeStringToEnumHash["1week"] = Timeframe::Week1;
}

QString CoinEx::getSymbol(const TradingPair &pair)
{
    return QStringLiteral("%1%2").arg(pair.baseCurrency.nameString, pair.quoteCurrency.nameString);
}
