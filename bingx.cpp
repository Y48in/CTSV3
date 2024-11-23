#include "bingx.h"
#include "ICandleHistoryDigest.h"
#include "qcompressor.h"

BingX::BingX()
{
    fillTimeframeStringToEnumHash();

    BrokerEndpoint endpoint;
    {
        endpoint.environment = BrokerEnvironment::MainNet;
        endpoint.market = MarketType::Spot;
        endpoint.url = QUrl {"https://open-api.bingx.com"};
        // endpoint.url = QUrl {"https://open-api.bingx.io"};
        restEndpoints[endpoint.environment][endpoint.market] = endpoint;
    }
    {
        endpoint.environment = BrokerEnvironment::MainNet;
        endpoint.market = MarketType::Spot;
        endpoint.url = QUrl {"wss://open-api-ws.bingx.com/market"};
        publicWebSocketStreamEndpoints[endpoint.environment][endpoint.market] = endpoint;
        initializeChosenSpotPublicStreamEndpoint(endpoint.environment);
    }
    {
        endpoint.environment = BrokerEnvironment::MainNet;
        endpoint.market = MarketType::Spot;
        endpoint.url = QUrl {"wss://open-api-ws.bingx.com/market"};
        privateWebSocketStreamEndpoints[endpoint.environment][endpoint.market] = endpoint;
    }
}

BrokerType::BrokerTypeEnum BingX::brokerType() const
{
    return BrokerType::BingX;
}

double BingX::takerFee(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market)
{
    return 0.001;
}

bool BingX::isTradeable(const TradingPair &pair)
{
    return tradeablePairs.contains(pair);
}

double BingX::pairPriceStep(const TradingPair &pair)
{
    return pairInfos[pair].priceStep;
}

double BingX::pairBaseQuantityStep(const TradingPair &pair)
{
    return pairInfos[pair].baseQuantityStep;
}

double BingX::pairMinNotional(const TradingPair &pair)
{
    return pairInfos[pair].minNotional;
}

double BingX::pairMaxNotional(const TradingPair &pair)
{
    return pairInfos[pair].maxNotional;
}

void BingX::requestLatestCandleData(QObject *recipientContext, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, quint32 limit)
{
    requestCandleData(recipientContext, environment, market, candleID, QDateTime(), QDateTime(), limit);
}

void BingX::requestCandleData(QObject *recipientContext, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, QDateTime startTime, QDateTime endTime, quint32 limit)
{
    if(!checkAndConsumeGroupLimit(1))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 called requestCandleData for pair %3 timeframe %4, from time %5 to %6, limit %7. BUT rate limit reached. Aborted.").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe), startTime.toString("yyyy-MM-dd_hh:mm:ss.z"), endTime.toString("yyyy-MM-dd_hh:mm:ss.z")).arg(limit));
        return;
    }
    auto responseHandler = [=, this](int statusCode, QJsonObject errorObject, QJsonDocument response) {
        // indicates a successful response
        if(statusCode == 200)
        {
            recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 received requestCandleData for pair %3 timeframe %4, from time %5 to %6, limit %7").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe), startTime.toString("yyyy-MM-dd_hh:mm:ss.z"), endTime.toString("yyyy-MM-dd_hh:mm:ss.z")).arg(limit));
            auto digestObjectRawPtr = dynamic_cast<ICandleHistoryDigest *>(recipientContext);
            if(!digestObjectRawPtr)
                return;
            QJsonObject responseObject = response.object();
            QJsonArray dataArray = responseObject.value("data").toArray();
            QMap<QDateTime, CandleData> result;
            for(const auto &entry : std::as_const(dataArray))
            {
                QJsonArray klineArray = entry.toArray();
                CandleData candleData;
                for(qsizetype i {0}; i < klineArray.size(); ++i)
                {
                    switch (i) {
                    case 0: candleData.candleOpenTime = QDateTime::fromMSecsSinceEpoch(klineArray[i].toVariant().toLongLong()); break;
                    case 1: candleData.openPrice = klineArray[i].toVariant().toDouble(); break;
                    case 2: candleData.highestPrice = klineArray[i].toVariant().toDouble(); break;
                    case 3: candleData.lowestPrice = klineArray[i].toVariant().toDouble(); break;
                    case 4: candleData.closePrice = klineArray[i].toVariant().toDouble(); break;
                    case 5: candleData.baseVolume = klineArray[i].toVariant().toDouble(); break;
                        // candle close time, not used
                    case 6: break;
                    case 7: candleData.quoteVolume = klineArray[i].toVariant().toDouble(); break;
                    default:
                        break;
                    }
                }
                result.insert(candleData.candleOpenTime, candleData);
            }
            // if(result.isEmpty())
            //     qDebug().noquote() << response.toJson();
            digestObjectRawPtr->candleHistoryDataReceived(candleID, result);
        }
        else
        {
            int errorCode = errorObject.value("code").toVariant().toInt();
            QString errorDescription = errorObject.value("msg").toVariant().toString();
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 requestCandleData received status %3: request failed with error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)).arg(statusCode).arg(errorCode).arg(errorDescription));
        }
    };
    QMap<QString, QString> parameters;
    parameters.insert("symbol", getSymbol(candleID.tradingPair));
    QString timeframeString;
    switch (candleID.timeframe) {
    case Timeframe::Min1: timeframeString = "1m"; break;
    case Timeframe::Min3: timeframeString = "3m"; break;
    case Timeframe::Min5: timeframeString = "5m"; break;
    case Timeframe::Min15: timeframeString = "15m"; break;
    case Timeframe::Min30: timeframeString = "30m"; break;
    case Timeframe::Hour1: timeframeString = "1h"; break;
    case Timeframe::Hour2: timeframeString = "2h"; break;
    case Timeframe::Hour4: timeframeString = "4h"; break;
    case Timeframe::Hour6: timeframeString = "6h"; break;
    case Timeframe::Hour8: timeframeString = "8h"; break;
    case Timeframe::Hour12: timeframeString = "12h"; break;
    case Timeframe::Day1: timeframeString = "1d"; break;
    case Timeframe::Day3: timeframeString = "3d"; break;
    case Timeframe::Week1: timeframeString = "1w"; break;
    case Timeframe::Month1: timeframeString = "1M"; break;
    default:
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 called requestCandleData for pair %3 with unsupported timeframe %4, from time %5 to %6, limit %7").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe), startTime.toString("yyyy-MM-dd_hh:mm:ss.z"), endTime.toString("yyyy-MM-dd_hh:mm:ss.z")).arg(limit));
        return;
    }
    parameters.insert("interval", timeframeString);
    if(startTime.isValid())
        parameters.insert("startTime", QStringLiteral("%1").arg(startTime.toMSecsSinceEpoch()));
    if(endTime.isValid())
        parameters.insert("endTime", QStringLiteral("%1").arg(endTime.toMSecsSinceEpoch()));
    if(limit != 0)
        parameters.insert("limit", QStringLiteral("%1").arg(limit));
    recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 called requestCandleData for pair %3 timeframe %4, from time %5 to %6, limit %7").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe), startTime.toString("yyyy-MM-dd_hh:mm:ss.z"), endTime.toString("yyyy-MM-dd_hh:mm:ss.z")).arg(limit));
    prepareAndSendAPIRequest(recipientContext, environment, market, "requestCandleData", "/openApi/spot/v2/market/kline", HTTPRequestType::GET, "", parameters, BrokerAPIRequestSecurityType::NONE, responseHandler);
}

quint32 BingX::candleDataRequestBatchMax(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market)
{
    switch (market) {
    case MarketType::Spot:
    {
        return 1000;
    }
    break;
    default:
        return 0;
    }
}

void BingX::placeSpotOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, QSharedPointer<BingXSpotOrder> spotOrder)
{
    static RateLimit endpointSpecificLimit {1000, 2};
    if(!endpointSpecificLimit.canUseLimit(1))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 account %2 called placeSpotOrder with orderID %3. BUT endpoint specific rate limit reached. Queuing it for next interval").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), spotOrder->userOrderID));
        QTimer::singleShot(endpointSpecificLimit.msecsToReset(), this, [=, this]() {
            placeSpotOrder(environment, credentials, spotOrder);
        });
        return;
    }
    endpointSpecificLimit.useLimit(1);
    if(!checkAndConsumeGroupLimit(3))
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 called placeSpotOrder with orderID %3. BUT group rate limit reached. Queuing it for next interval").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), spotOrder->userOrderID));
        QTimer::singleShot(groupRateLimits[3]->msecsToReset(), this, [=, this]() {
            placeSpotOrder(environment, credentials, spotOrder);
        });
        return;
    }
    auto &brokerAccountObject = createAndReturnBrokerAccountObject(environment, credentials);
    auto responseHandler = [=, this](int statusCode, QJsonObject errorObject, QJsonDocument response) {
        // indicates a successful response
        if(statusCode == 200)
        {
            recordLog(Logger::Green, Logger::Operational, QStringLiteral("Environment %1 account %2 placeSpotOrder for orderID %3 success. msg: %4").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), spotOrder->userOrderID, response.toJson()));
            QJsonObject responseObject = response.object();
        }
        else
        {
            int errorCode = errorObject.value("code").toVariant().toInt();
            QString errorDescription = errorObject.value("msg").toVariant().toString();
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 placeSpotOrder received status %3: request failed with error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString()).arg(statusCode).arg(errorCode).arg(errorDescription));
        }
    };
    QMap<QString, QString> parameters;
    parameters.insert("symbol", getSymbol(spotOrder->pair));
    parameters.insert("side", spotOrder->side == OrderSide::Buy ? "BUY" : "SELL");
    switch (spotOrder->type) {
    case BingXSpotOrderType::Market:
    {
        parameters.insert("type", "MARKET");
        if(spotOrder->quantity < 0)
            parameters.insert("quoteOrderQty", QStringLiteral("%1").arg(spotOrder->quoteOrderQuantity, 0, 'f', 15));
        else
            parameters.insert("quantity", QStringLiteral("%1").arg(spotOrder->quantity, 0, 'f', 15));
        if(!spotOrder->userOrderID.isEmpty())
            parameters.insert("newClientOrderId", spotOrder->userOrderID);
        if(spotOrder->timeInForce != BingXTimeInForce::GTC)
        {
            switch (spotOrder->timeInForce) {
            case BingXTimeInForce::IOC:
                parameters.insert("timeInForce", "IOC");
                break;
            case BingXTimeInForce::PostOnly:
                parameters.insert("timeInForce", "PostOnly");
                break;
            default:
                return;
            }
        }
    }
    break;
    default:
        return;
    }
    QStringList paramsStringList;
    for(auto i = parameters.cbegin(), end = parameters.cend(); i != end; ++i)
    {
        paramsStringList.append(QStringLiteral("%1:%2").arg(i.key(), i.value()));
    }
    recordLog(Logger::Green, Logger::Operational, QStringLiteral("Environment %1 account %2 called placeSpotOrder with orderID %3. params: %4").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), spotOrder->userOrderID, paramsStringList.join(',')));
    prepareAndSendAPIRequest(static_cast<QObject *>(this), environment, MarketType::Spot, "placeSpotOrder", "/openApi/spot/v1/trade/order", HTTPRequestType::POST, "", parameters, BrokerAPIRequestSecurityType::PRIVATE, responseHandler, brokerAccountObject);
}

void BingX::openPrivateStream(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market)
{
    if(market != MarketType::Spot)
        return;
    recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 account %2 market %3 called openPrivateStream").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)));
    // return if socket is not in disconnected state
    // first generate a new listenKey, then open the webSocket connection
    // start reconnectionTimer to retry if failed
    // on receiving listenKey, before opening, return if the socket is already connected
    auto &brokerAccountObject = createAndReturnBrokerAccountObject(environment, credentials);
    if(brokerAccountObject->privateSpotWebSocket.webSocketConnection.state() != QAbstractSocket::UnconnectedState)
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 account %2 market %3 called openPrivateStream but it is not in disconnected state. returning.").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)));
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
            recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 new listenKey: %4").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market), privateStream.listenKey.last(4)));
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
            int errorCode = errorObject.value("code").toVariant().toInt();
            QString errorDescription = errorObject.value("msg").toVariant().toString();
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 openPrivateStream received status %4: request failed with error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)).arg(statusCode).arg(errorCode).arg(errorDescription));
        }
    };
    QMap<QString, QString> parameters;
    prepareAndSendAPIRequest(static_cast<QObject *>(this), environment, market, "Generate ListenKey", "/openApi/user/auth/userDataStream", HTTPRequestType::POST, "", parameters, BrokerAPIRequestSecurityType::PRIVATE, responseHandler, brokerAccountObject);
}

void BingX::extendPrivateStreamListenKey(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market)
{
    if(market != MarketType::Spot)
        return;
    recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 account %2 market %3 called extendPrivateStreamListenKey").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)));
    // send extend listenKey validity command
    auto &brokerAccountObject = createAndReturnBrokerAccountObject(environment, credentials);
    auto &privateStream = brokerAccountObject->privateSpotWebSocket;
    QByteArray listenKey = privateStream.listenKey;
    auto responseHandler = [=, this](int statusCode, QJsonObject errorObject, QJsonDocument response) {
        // indicates a successful response
        if(statusCode == 200)
        {
            recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 extended listen key %4 successfully").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market), listenKey.last(4)));
        }
        else
        {
            int errorCode = errorObject.value("code").toVariant().toInt();
            QString errorDescription = errorObject.value("msg").toVariant().toString();
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 extendPrivateStreamListenKey received status %4: request failed with error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)).arg(statusCode).arg(errorCode).arg(errorDescription));
        }
    };
    QMap<QString, QString> parameters;
    parameters.insert("listenKey", listenKey);
    prepareAndSendAPIRequest(static_cast<QObject *>(this), environment, market, "Extend ListenKey", "/openApi/user/auth/userDataStream", HTTPRequestType::PUT, "", parameters, BrokerAPIRequestSecurityType::PRIVATE, responseHandler, brokerAccountObject);
}

void BingX::getPairInfos(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market)
{
    if(market != MarketType::Spot)
        return;
    recordLog(Logger::Green, Logger::Operational, QStringLiteral("Environment %1 market %2 called getPairInfos").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)));
    auto responseHandler = [=, this](int statusCode, QJsonObject errorObject, QJsonDocument response) {
        // indicates a successful response
        if(statusCode == 200)
        {
            recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 market %2 received pair infos successfully").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)));
            QJsonArray symbolsArray = response.object().value("data").toObject().value("symbols").toArray();
            pairInfos.clear();
            tradeablePairs.clear();
            for(const auto &entry : std::as_const(symbolsArray))
            {
                QJsonObject pairInfoObject = entry.toObject();

                QString pairString = pairInfoObject.value("symbol").toVariant().toString();
                QStringList pairStringList = pairString.split('-');
                if(pairStringList.size() < 2)
                    continue;
                TradingPair pair {Currency {pairStringList[0]}, Currency {pairStringList[1]}};
                auto &targetPairInfo = pairInfos[pair];
                targetPairInfo.symbol = pairString;
                targetPairInfo.priceStep = pairInfoObject.value("tickSize").toVariant().toDouble();
                targetPairInfo.baseQuantityStep = pairInfoObject.value("stepSize").toVariant().toDouble();
                targetPairInfo.minNotional = pairInfoObject.value("minNotional").toVariant().toDouble();
                targetPairInfo.maxNotional = pairInfoObject.value("maxNotional").toVariant().toDouble();

                bool isOnline = pairInfoObject.value("status").toVariant().toInt() == 1;
                bool apiStateBuy = pairInfoObject.value("apiStateBuy").toVariant().toBool();
                bool apiStateSell = pairInfoObject.value("apiStateSell").toVariant().toBool();
                if(!isOnline || !apiStateBuy || !apiStateSell)
                    continue;
                tradeablePairs.insert(pair);
            }
            emit tradeablePairsUpdated(environment, market, tradeablePairs);
        }
        else
        {
            int errorCode = errorObject.value("code").toVariant().toInt();
            QString errorDescription = errorObject.value("msg").toVariant().toString();
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 receive pair infos received status %3: request failed with error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)).arg(statusCode).arg(errorCode).arg(errorDescription));
        }
    };
    QMap<QString, QString> parameters;
    prepareAndSendAPIRequest(static_cast<QObject *>(this), environment, market, "Get Pair Infos", "/openApi/spot/v1/common/symbols", HTTPRequestType::GET, "", parameters, BrokerAPIRequestSecurityType::NONE, responseHandler);
}

void BingX::subscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(tradeSubscriptions[environment][market].contains(pair))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 subscribeTrades for pair %3 called but it is already subscribed").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), pair.toString()));
        return;
    }
    tradeSubscriptions[environment][market].insert(pair);
    auto &endpoint = spotPublicWebSocketStreams[environment];
    if(!endpoint)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 subscribeTrades called but endpoint is not initialized yet").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)));
        return;
    }
    endpoint->tradeSubscriptionsRequired.insert(pair);
    endpoint->tradeUnsubscriptionsRequired.remove(pair);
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

void BingX::unSubscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(!tradeSubscriptions[environment][market].contains(pair))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 unSubscribeTrades for pair %3 called but it is already unsubscribed").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), pair.toString()));
        return;
    }
    tradeSubscriptions[environment][market].remove(pair);
    auto &endpoint = spotPublicWebSocketStreams[environment];
    if(!endpoint)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 unSubscribeTrades called but endpoint is not initialized yet").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)));
        return;
    }
    endpoint->tradeUnsubscriptionsRequired.insert(pair);
    endpoint->tradeSubscriptionsRequired.remove(pair);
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

void BingX::subscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID)
{
    if(candleSubscriptions[environment][market].contains(candleID))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 subscribeCandles for pair %3 timeframe %4 called but it is already subscribed").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)));
        return;
    }
    candleSubscriptions[environment][market].insert(candleID);
    auto &endpoint = spotPublicWebSocketStreams[environment];
    if(!endpoint)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 subscribeCandles called but endpoint is not initialized yet").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)));
        return;
    }
    endpoint->candleSubscriptionsRequired.insert(candleID);
    endpoint->candleUnsubscriptionsRequired.remove(candleID);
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

void BingX::unSubscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID)
{
    if(!candleSubscriptions[environment][market].contains(candleID))
    {
        recordLog(Logger::Yellow, Logger::Operational, QStringLiteral("Environment %1 market %2 unSubscribeCandles for pair %3 timeframe %4 called but it is already subscribed").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)));
        return;
    }
    candleSubscriptions[environment][market].remove(candleID);
    auto &endpoint = spotPublicWebSocketStreams[environment];
    if(!endpoint)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 unSubscribeCandles called but endpoint is not initialized yet").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market)));
        return;
    }
    endpoint->candleUnsubscriptionsRequired.insert(candleID);
    endpoint->candleSubscriptionsRequired.remove(candleID);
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

void BingX::fetchAllBalances(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market)
{
    if(market != MarketType::Spot)
        return;
    recordLog(Logger::Green, Logger::Operational, QStringLiteral("Environment %1 account %2 market %3 called fetchAllBalances").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)));
    // send extend listenKey validity command
    auto &brokerAccountObject = createAndReturnBrokerAccountObject(environment, credentials);
    auto responseHandler = [=, this](int statusCode, QJsonObject errorObject, QJsonDocument response) {
        // indicates a successful response
        if(statusCode == 200)
        {
            QHash<Currency, SpotCurrencyBalanceStatus> balances;
            QJsonArray balancesArray = response.object().value("data").toObject().value("balances").toArray();
            recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 received assets successfully: \n%4").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market), QJsonDocument {balancesArray}.toJson()));
            for(const auto &entry : std::as_const(balancesArray))
            {
                QJsonObject balanceObject = entry.toObject();
                SpotCurrencyBalanceStatus balance;
                Currency currency {balanceObject.value("asset").toVariant().toString()};
                balance.free = balanceObject.value("free").toVariant().toDouble();
                balance.blocked = balanceObject.value("locked").toVariant().toDouble();
                balances.insert(currency, balance);
            }
            emit spotBalancesFetched(environment, credentials, balances);
        }
        else
        {
            int errorCode = errorObject.value("code").toVariant().toInt();
            QString errorDescription = errorObject.value("msg").toVariant().toString();
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 fetchAllBalances received status %4: request failed with error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(market)).arg(statusCode).arg(errorCode).arg(errorDescription));
        }
    };
    QMap<QString, QString> parameters;
    QString apiRequestEndpoint = "/openApi/spot/v1/account/balance";
    prepareAndSendAPIRequest(static_cast<QObject *>(this), environment, market, "Fetch All Assets", apiRequestEndpoint, HTTPRequestType::GET, "", parameters, BrokerAPIRequestSecurityType::PRIVATE, responseHandler, brokerAccountObject);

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
        if(dataTypeJsonValue.toVariant().toString() == "spot.executionReport")
        {
            QJsonObject dataObject = jsonObject.value("data").toObject();
            BingXSpotOrderUpdateReport report;
            QString tradingPairString = dataObject.value("s").toVariant().toString();
            QStringList tradingPairStringSplit = tradingPairString.split('-');
            if(tradingPairStringSplit.size() < 2)
                return;
            report.eventType = dataObject.value("e").toVariant().toString();
            report.tradingPair = TradingPair {Currency {tradingPairStringSplit[0]}, Currency {tradingPairStringSplit[1]}};
            report.orderSide = dataObject.value("S").toVariant().toString() == "BUY" ? OrderSide::Buy : OrderSide::Sell;
            QString orderTypeString = dataObject.value("o").toVariant().toString();
            report.orderType = orderTypeString == "MARKET" ? BingXSpotOrderType::Market : orderTypeString == "LIMITED" ? BingXSpotOrderType::Limit : orderTypeString == "TAKE_STOP_Limit" ? BingXSpotOrderType::Take_Stop_Limit : orderTypeString == "TAKE_STOP_MARKET" ? BingXSpotOrderType::Take_Stop_Market : orderTypeString == "TRIGGER_Limit" ? BingXSpotOrderType::Trigger_Limit : BingXSpotOrderType::Trigger_Market;
            report.originalOrderBaseQuantity = dataObject.value("q").toVariant().toDouble();
            report.originalOrderBasePrice = dataObject.value("p").toVariant().toDouble();
            report.transactionType = dataObject.value("x").toVariant().toString();
            QString orderStatusString = dataObject.value("X").toVariant().toString();
            report.orderStatus = orderStatusString == "NEW" ? BingXSpotOrderStatus::NEW : orderStatusString == "PENDING" ? BingXSpotOrderStatus::PENDING : orderStatusString == "PARTIALLY_FILLED" ? BingXSpotOrderStatus::PARTIALLY_FILLED : orderStatusString == "FILLED" ? BingXSpotOrderStatus::FILLED : orderStatusString == "CANCELED" ? BingXSpotOrderStatus::CANCELED : BingXSpotOrderStatus::FAILED;
            report.orderID = dataObject.value("i").toVariant().toString();
            report.lastTransactionBaseQuantity = dataObject.value("l").toVariant().toDouble();
            report.accumulatedBaseQuantity = dataObject.value("z").toVariant().toDouble();
            report.lastTransactionBasePrice = dataObject.value("L").toVariant().toDouble();
            report.feeQuantity = dataObject.value("n").toVariant().toDouble();
            report.currencyUsedForFee = Currency {dataObject.value("N").toVariant().toString()};
            report.transactionTime = QDateTime::fromMSecsSinceEpoch(dataObject.value("T").toVariant().toLongLong());
            report.transactionID = dataObject.value("t").toVariant().toString();
            report.orderCreationTime = QDateTime::fromMSecsSinceEpoch(dataObject.value("O").toVariant().toLongLong());
            report.accumulatedTransactionQuoteQuantity = dataObject.value("Z").toVariant().toDouble();
            report.lastTransactionQuoteQuantity = dataObject.value("Y").toVariant().toDouble();
            report.originalQuoteQuantity = dataObject.value("Q").toVariant().toDouble();
            emit spotOrderUpdateReport(account->environment, account->credentials, report);
            return;
        }
        return;
    }
    QJsonValue eventTypeJsonValue = jsonObject.value("e");
    if(!eventTypeJsonValue.isUndefined())
    {
        // it means the data is account balance update data
        if(eventTypeJsonValue.toVariant().toString() == "ACCOUNT_UPDATE")
        {
            QJsonValue assetsJsonValue = jsonObject.value("a");
            QJsonObject assetsJsonObject = assetsJsonValue.toObject();
            QJsonArray changedAssetBalanceArray = assetsJsonObject.value("B").toArray();
            recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 received balance changes \n%5").arg(BrokerEnvironment::getStringRepresentation(account->environment), account->credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), account->privateSpotWebSocket.url.toDisplayString(), QJsonDocument {changedAssetBalanceArray}.toJson()));
            for(const auto &entry : std::as_const(changedAssetBalanceArray))
            {
                QJsonObject assetChangeDeteils = entry.toObject();
                Currency currency {assetChangeDeteils.value("a").toVariant().toString()};
                double freeQuantity = assetChangeDeteils.value("cw").toVariant().toDouble();
                double lockedQuantity = assetChangeDeteils.value("lk").toVariant().toDouble();
                emit spotBalanceChanged(account->environment, account->credentials, currency, SpotCurrencyBalanceStatus {freeQuantity, lockedQuantity});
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
        recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 received ping, responded with pong. time field: %5").arg(BrokerEnvironment::getStringRepresentation(account->environment), account->credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), account->privateSpotWebSocket.url.toDisplayString(), timeFieldJsonValue.toString()));
        return;
    }
    QJsonValue idJsonValue = jsonObject.value("id");
    if(!idJsonValue.isUndefined())
    {
        // it means the data is ack/nack data related to a request
        QString id = idJsonValue.toVariant().toString();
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
    for(auto i = params.cbegin(), end = params.cend(); i != end; ++i)
    {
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
        auto initializeForSpot = [=, this]() {
            auto &privateStream = brokerAccountDetails->privateSpotWebSocket;
            privateStream.environment = BrokerEnvironment::MainNet;
            privateStream.market = MarketType::Spot;
            privateStream.url = privateWebSocketStreamEndpoints[BrokerEnvironment::MainNet][MarketType::Spot].url;
            privateStream.reconnectTimer.setInterval(10000);
            privateStream.extendListenKeyTimer.setInterval(1000*60*30);
            QWeakPointer<BrokerAccountDetails> brokerAccountWeakPtr = brokerAccountDetails;
            QObject::connect(&privateStream.webSocketConnection, &QWebSocket::disconnected, this, [=, this]() {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                recordLog(Logger::Yellow, Logger::Infrastructural, QStringLiteral("Environment %1 account %2 market %3 private stream %4 disconnected").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                brokerAccountSptr->privateSpotWebSocket.extendListenKeyTimer.stop();
                if(!brokerAccountSptr->privateSpotStreamRequired)
                    return;
                brokerAccountSptr->privateSpotWebSocket.reconnectTimer.start();
            });
            QObject::connect(&brokerAccountDetails->privateSpotWebSocket.extendListenKeyTimer, &QTimer::timeout, this, [=, this]() {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 extending listenKey %5").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()).arg(brokerAccountSptr->privateSpotWebSocket.listenKey.last(4)));
                extendPrivateStreamListenKey(environment, brokerAccountSptr->credentials, MarketType::Spot);
            });
            QObject::connect(&brokerAccountDetails->privateSpotWebSocket.webSocketConnection, &QWebSocket::pong, this, [=, this](quint64 elapsedTime, const QByteArray &payload) {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 pong received: %5ms").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()).arg(elapsedTime));
                brokerAccountSptr->privateSpotWebSocket.latencyMS = elapsedTime;
            });
            QObject::connect(&brokerAccountDetails->privateSpotWebSocket.webSocketConnection, &QWebSocket::errorOccurred, this, [=, this](QAbstractSocket::SocketError error) {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()).arg(error).arg(brokerAccountSptr->privateSpotWebSocket.webSocketConnection.errorString()));
            });
            QObject::connect(&brokerAccountDetails->privateSpotWebSocket.webSocketConnection, &QWebSocket::connected, this, [=, this]() {
                auto brokerAccountSptr = brokerAccountWeakPtr.lock();
                if(!brokerAccountSptr)
                    return;
                recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 connected").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                brokerAccountSptr->privateSpotWebSocket.extendListenKeyTimer.start();
                brokerAccountSptr->privateSpotWebSocket.reconnectTimer.stop();
                // fetch all balances upon connection/reconnection
                fetchAllBalances(environment, credentials, MarketType::Spot);
                // subscribe to all private streams
                QHash<QString, QString> params;
                params["reqType"] = "sub";
                {
                    // subscribe to order updates
                    recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 subscribing to order updates...").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                    params["dataType"] = "spot.executionReport";
                    auto responseHandler = [=, this](const QJsonDocument &response) {
                        QJsonObject responseObject = response.object();
                        int code = responseObject.value("code").toVariant().toInt();
                        if(code == 0)
                        {
                            recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 subscription to order updates successful").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                        }
                        else
                        {
                            QString errorDescription = responseObject.value("msg").toVariant().toString();
                            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 subscription to order updates failed: Error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot)).arg(code).arg(errorDescription));
                        }
                    };
                    sendWebSocketStreamRequest(params, responseHandler, brokerAccountSptr->privateSpotWebSocket);
                }
                {
                    // subscribe to order updates
                    recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 subscribing to balance changes...").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                    params["dataType"] = "ACCOUNT_UPDATE";
                    auto responseHandler = [=, this](const QJsonDocument &response) {
                        QJsonObject responseObject = response.object();
                        int code = responseObject.value("code").toVariant().toInt();
                        if(code == 0)
                        {
                            recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 account %2 market %3 private stream %4 subscription to balance changes successful").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString()));
                        }
                        else
                        {
                            QString errorDescription = responseObject.value("msg").toVariant().toString();
                            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 subscription to balance changes failed: Error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot)).arg(code).arg(errorDescription));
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
                recordLog(Logger::Green, Logger::ProgrammerDebug, QStringLiteral("Environment %1 account %2 market %3 private stream %4 text message received: %5").arg(BrokerEnvironment::getStringRepresentation(brokerAccountSptr->environment), credentials.toShortString(), MarketType::getStringRepresentation(MarketType::Spot), brokerAccountSptr->privateSpotWebSocket.url.toDisplayString(), message));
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

void BingX::prepareAndSendAPIRequest(QObject *requester, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, QString requestDisplayName, QString apiRESTRequestEndpoint, HTTPRequestType::HTTPRequestTypeEnum apiRESTHTTPRequestType, QString apiWebSocketRequestMethod, QMap<QString, QString> parameters, BrokerAPIRequestSecurityType::BrokerAPIRequestSecurityTypeEnum requestSecurityType, std::function<void (int, QJsonObject, QJsonDocument)> responseHandler, QSharedPointer<BrokerAccountDetails> associatedBrokerAccount, quint32 orderRateCount, int timeout)
{
    QWeakPointer<BrokerAccountDetails> associatedBrokerAccountWeakPtr {associatedBrokerAccount};
    auto auxiliaryResponseHandler = [=, this](QUrl endpointUrl, int statusCode, QJsonObject errorObject, QJsonDocument response, QHash<int, QPair<quint32, quint32> > returnedWeightRateLimits, QHash<int, QPair<quint32, quint32> > returnedOrderRateLimits) {
        auto associatedBrokerAccountSptr = associatedBrokerAccountWeakPtr.lock();
        if(!processRequestAPIResponseHeaders(endpointUrl, environment, market, statusCode, errorObject, response, returnedWeightRateLimits, associatedBrokerAccountSptr, returnedOrderRateLimits))
        {
            return;
        }
        responseHandler(statusCode, errorObject, response);
    };
    sendAPIRequest(requester, environment, market, requestDisplayName, apiRESTRequestEndpoint, apiRESTHTTPRequestType, apiWebSocketRequestMethod, parameters, requestSecurityType, auxiliaryResponseHandler, associatedBrokerAccount, orderRateCount, timeout);
}

void BingX::sendAPIRequest(QObject *requester, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, QString requestDisplayName, QString apiRESTRequestEndpoint, HTTPRequestType::HTTPRequestTypeEnum apiRESTHTTPRequestType, QString apiWebSocketRequestMethod, QMap<QString, QString> parameters, BrokerAPIRequestSecurityType::BrokerAPIRequestSecurityTypeEnum requestSecurityType, std::function<void (QUrl, int, QJsonObject, QJsonDocument, QHash<int, QPair<quint32, quint32> >, QHash<int, QPair<quint32, quint32> >)> responseHandler, QSharedPointer<BrokerAccountDetails> associatedBrokerAccount, quint32 orderRateCount, int timeout)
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
        for(auto i = parameters.cbegin(), end = parameters.cend(); i != end; ++i)
        {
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
    urlQuery.addQueryItem("timestamp", QStringLiteral("%1").arg(QDateTime::currentMSecsSinceEpoch()));
    if(requestSecurityType == BrokerAPIRequestSecurityType::PRIVATE)
    {
        QByteArray requestBody = urlQuery.query().toUtf8();
        QByteArray &secretKey = associatedBrokerAccount->credentials.secretKey;
        QByteArray signature = QMessageAuthenticationCode::hash(requestBody, secretKey, QCryptographicHash::Sha256).toHex();
        urlQuery.addQueryItem("signature", signature);
    }
    requestUrl.setQuery(urlQuery);
    request.setUrl(requestUrl);
    // qDebug().nospace().noquote() << urlQuery.toString();
    // qDebug().nospace().noquote() << requestUrl.path();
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

void BingX::initializeChosenSpotPublicStreamEndpoint(BrokerEnvironment::BrokerEnvironmentEnum environment)
{
    auto &endpointSptr = spotPublicWebSocketStreams[environment];
    endpointSptr.reset(new WebSocketPublicDataStreamEndpoint);
    endpointSptr->url = publicWebSocketStreamEndpoints[environment][MarketType::Spot].url;
    endpointSptr->environment = environment;
    endpointSptr->market = MarketType::Spot;
    endpointSptr->reconnectTimer.setInterval(10000);
    endpointSptr->reconnectTimer.start();
    endpointSptr->messageRateLimit.reset(new RateLimit {webSocketStreamMessageLimitIntervalMS, webSocketStreamMessageLimitAmount});
    auto openWebSocket = [=, this]() {
        auto &endpointSptr = spotPublicWebSocketStreams[environment];
        auto &webSocket = endpointSptr->webSocketConnection;
        if(webSocket.state() != QAbstractSocket::UnconnectedState)
            return;
        recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 public stream %3 automatically attempting connection...").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment),MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString()));
        webSocket.open(endpointSptr->url);
    };
    QObject::connect(&endpointSptr->reconnectTimer, &QTimer::timeout, this, [=, this]() {
        openWebSocket();
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::pong, this, [=, this](quint64 elapsedTime, const QByteArray &payload) {
        auto &endpointSptr = spotPublicWebSocketStreams[environment];
        recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 pong received: %4ms").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString()).arg(elapsedTime));
        endpointSptr->latencyMS = elapsedTime;
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::errorOccurred, this, [=, this](QAbstractSocket::SocketError error) {
        auto &endpointSptr = spotPublicWebSocketStreams[environment];
        recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString()).arg(error).arg(endpointSptr->webSocketConnection.errorString()));
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::disconnected, this, [=, this]() {
        auto &endpointSptr = spotPublicWebSocketStreams[environment];
        recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 disconnected. reconnecting...").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString()));
        endpointSptr->reconnectTimer.start();
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::connected, this, [=, this]() {
        auto &endpointSptr = spotPublicWebSocketStreams[environment];
        endpointSptr->reconnectTimer.stop();
        recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 connected").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment),MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString()));
        endpointSptr->tradeSubscriptionsRequired = tradeSubscriptions[environment][MarketType::Spot];
        endpointSptr->candleSubscriptionsRequired = candleSubscriptions[environment][MarketType::Spot];
        endpointSptr->subscriptionTimer.setInterval(webSocketStreamMessageLimitIntervalMS);
        QObject::connect(&endpointSptr->subscriptionTimer, &QTimer::timeout, this, [=, this]() {
            auto &endpointSptr = spotPublicWebSocketStreams[environment];
            attemptPublicStreamSubscriptions(endpointSptr);
        });
        endpointSptr->subscriptionTimer.start();
        attemptPublicStreamSubscriptions(endpointSptr);
        endpointSptr->unsubscriptionTimer.setInterval(webSocketStreamMessageLimitIntervalMS);
        QObject::connect(&endpointSptr->unsubscriptionTimer, &QTimer::timeout, this, [=, this]() {
            auto &endpointSptr = spotPublicWebSocketStreams[environment];
            attemptPublicStreamUnsubscriptions(endpointSptr);
        });
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::textMessageReceived, this, [&](const QString &message) {
        auto &endpointSptr = spotPublicWebSocketStreams[environment];
        recordLog(Logger::Green, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 public stream %3 text message received: %4").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), message));
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::binaryMessageReceived, this, [=, this](const QByteArray &message) {
        auto &endpointSptr = spotPublicWebSocketStreams[environment];
        handleSpotPublicStreamBinaryMessageReceived(endpointSptr, message);
    });
    openWebSocket();
}

void BingX::handleSpotPublicStreamBinaryMessageReceived(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpoint, const QByteArray &message)
{
    QByteArray uncompressedMessage;
    QCompressor::gzipDecompress(message, uncompressedMessage);
    QJsonDocument jsonDoc = QJsonDocument::fromJson(uncompressedMessage);
    QJsonObject jsonObject = jsonDoc.object();
    QJsonValue dataTypeJsonValue = jsonObject.value("dataType");
    if(!dataTypeJsonValue.isUndefined())
    {
        // it is a type of stream data
        QStringList dataTypeParts = dataTypeJsonValue.toVariant().toString().split('@');
        if(dataTypeParts.size() < 2)
            return;
        const auto &afterAtSign = dataTypeParts[1];
        const auto &beforeAtSign = dataTypeParts[0];
        if(afterAtSign.contains("trade"))
        {
            const auto &pairString = beforeAtSign;
            QStringList pairStringParts = pairString.split('-');
            if(pairStringParts.size() < 2)
                return;
            const auto &baseCurrencyString = pairStringParts[0];
            const auto &quoteCurrencyString = pairStringParts[1];
            QJsonObject dataJsonObject = jsonObject.value("data").toObject();
            QSharedPointer<NewTradeReport> report {new NewTradeReport};
            report->time = QDateTime::fromMSecsSinceEpoch(dataJsonObject.value("T").toVariant().toLongLong());
            report->price = dataJsonObject.value("p").toVariant().toDouble();
            report->volume = dataJsonObject.value("q").toVariant().toDouble();
            report->takerSide = dataJsonObject.value("m").toVariant().toBool() ? OrderSide::Sell : OrderSide::Buy;
            emit newTrade(endpoint->environment, MarketType::Spot, TradingPair {Currency {baseCurrencyString}, Currency {quoteCurrencyString}}, report);
        }

        if(afterAtSign.contains("kline"))
        {
            const auto &pairString = beforeAtSign;
            QStringList pairStringParts = pairString.split('-');
            if(pairStringParts.size() < 2)
                return;
            const auto &baseCurrencyString = pairStringParts[0];
            const auto &quoteCurrencyString = pairStringParts[1];
            QJsonObject dataJsonObject = jsonObject.value("data").toObject();
            QSharedPointer<CandleData> report {new CandleData};
            CandleID candleID;
            candleID.tradingPair = TradingPair {Currency {baseCurrencyString}, Currency {quoteCurrencyString}};
            QStringList klineParts = afterAtSign.split("_");
            if(klineParts.size() < 2)
                return;
            const auto &timeframeString = klineParts[1];
            if(!timeframeStringToEnumHash.contains(timeframeString))
                return;
            candleID.timeframe = timeframeStringToEnumHash[timeframeString];
            QJsonObject candleDataJsonObject = dataJsonObject.value("K").toObject();
            report->candleOpenTime = QDateTime::fromMSecsSinceEpoch(candleDataJsonObject.value("t").toVariant().toLongLong());
            report->openPrice = candleDataJsonObject.value("o").toVariant().toDouble();
            report->closePrice = candleDataJsonObject.value("c").toVariant().toDouble();
            report->highestPrice = candleDataJsonObject.value("h").toVariant().toDouble();
            report->lowestPrice = candleDataJsonObject.value("l").toVariant().toDouble();
            report->baseVolume = candleDataJsonObject.value("v").toVariant().toDouble();
            report->quoteVolume = candleDataJsonObject.value("q").toVariant().toDouble();
            emit newCandle(endpoint->environment, MarketType::Spot, candleID, report);
        }
    }
    QJsonValue idJsonValue = jsonObject.value("id");
    if(!idJsonValue.isUndefined())
    {
        // it means the data is ack/nack data related to a request
        QString id = idJsonValue.toVariant().toString();
        endpoint->webSocketRequestManager.handleJsonResponse(id, jsonDoc);
        return;
    }
}

void BingX::attemptPublicStreamSubscriptions(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpoint)
{
    // attempt trade subscriptions
    for(const auto &pair : std::as_const(endpoint->tradeSubscriptionsRequired))
        if(!attemptPublicStreamTradeSubscription(endpoint, pair))
            return;
    // attempt candle subscriptions
    for(const auto &candleID : std::as_const(endpoint->candleSubscriptionsRequired))
        if(!attemptPublicStreamCandleSubscription(endpoint, candleID))
            return;
}

void BingX::attemptPublicStreamUnsubscriptions(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpoint)
{
    // attempt trade unsubscriptions
    for(const auto &pair : std::as_const(endpoint->tradeUnsubscriptionsRequired))
        if(!attemptPublicStreamTradeUnsubscription(endpoint, pair))
            return;
    // attempt candle unsubscriptions
    for(const auto &candleID : std::as_const(endpoint->candleUnsubscriptionsRequired))
        if(!attemptPublicStreamCandleUnsubscription(endpoint, candleID))
            return;
}

void BingX::checkPublicStreamAllSubscriptionsFinished(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr)
{
    if(!endpointSptr->tradeSubscriptionsRequired.isEmpty())
        return;
    if(!endpointSptr->candleSubscriptionsRequired.isEmpty())
        return;
    endpointSptr->subscriptionTimer.stop();
}

void BingX::checkPublicStreamAllUnsubscriptionsFinished(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr)
{
    if(!endpointSptr->tradeUnsubscriptionsRequired.isEmpty())
        return;
    if(!endpointSptr->candleUnsubscriptionsRequired.isEmpty())
        return;
    endpointSptr->unsubscriptionTimer.stop();
}

bool BingX::attemptPublicStreamTradeSubscription(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr, TradingPair pair)
{
    QWeakPointer<WebSocketPublicDataStreamEndpoint> endpointWeakPtr {endpointSptr};
    auto market = endpointSptr->market;
    switch (market) {
    case MarketType::Spot:
    {
        auto &rateLimit = endpointSptr->messageRateLimit;
        if(!rateLimit->canUseLimit(1))
            return false;
        rateLimit->useLimit(1);
        recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 public stream %3 subscribing to trades for pair %4").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), pair.toString()));
        QHash<QString, QString> params;
        params["reqType"] = "sub";
        params["dataType"] = QStringLiteral("%1@trade").arg(getSymbolStringForPair(pair));
        auto responseHandler = [=, this](const QJsonDocument &response) {
            auto endpointSptr = endpointWeakPtr.lock();
            if(!endpointSptr)
                return;
            QJsonObject responseObject = response.object();
            int code = responseObject.value("code").toVariant().toInt();
            if(code == 0)
            {
                recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 subscription to trades for pair %4 successful").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), pair.toString()));
                endpointSptr->tradeSubscriptionsRequired.remove(pair);
                endpointSptr->subscribedTrades.insert(pair);
                checkPublicStreamAllSubscriptionsFinished(endpointSptr);
                if(!tradeSubscriptions[endpointSptr->environment][endpointSptr->market].contains(pair))
                {
                    tradeSubscriptions[endpointSptr->environment][endpointSptr->market].insert(pair);
                    unSubscribeTrades(endpointSptr->environment, endpointSptr->market, pair);
                }
            }
            else
            {
                QString errorDescription = responseObject.value("msg").toVariant().toString();
                recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 public stream %3 subscription to trades for pair %4 failed: Error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), pair.toString()).arg(code).arg(errorDescription));
            }
        };
        sendWebSocketStreamRequest(params, responseHandler, *endpointSptr);
    }
    break;
    default:
        return false;
    }
    return true;
}

bool BingX::attemptPublicStreamTradeUnsubscription(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr, TradingPair pair)
{
    QWeakPointer<WebSocketPublicDataStreamEndpoint> endpointWeakPtr {endpointSptr};
    auto market = endpointSptr->market;
    switch (market) {
    case MarketType::Spot:
    {
        auto &rateLimit = endpointSptr->messageRateLimit;
        if(!rateLimit->canUseLimit(1))
            return false;
        rateLimit->useLimit(1);
        recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 public stream %3 unsubscribing from trades for pair %4").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), pair.toString()));
        QHash<QString, QString> params;
        params["reqType"] = "unsub";
        params["dataType"] = QStringLiteral("%1@trade").arg(getSymbolStringForPair(pair));
        auto responseHandler = [=, this](const QJsonDocument &response) {
            auto endpointSptr = endpointWeakPtr.lock();
            if(!endpointSptr)
                return;
            QJsonObject responseObject = response.object();
            int code = responseObject.value("code").toVariant().toInt();
            if(code == 0)
            {
                recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 unsubscription from trades for pair %4 successful").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), pair.toString()));
                endpointSptr->tradeUnsubscriptionsRequired.remove(pair);
                endpointSptr->subscribedTrades.remove(pair);
                checkPublicStreamAllUnsubscriptionsFinished(endpointSptr);
                if(tradeSubscriptions[endpointSptr->environment][endpointSptr->market].contains(pair))
                {
                    tradeSubscriptions[endpointSptr->environment][endpointSptr->market].remove(pair);
                    subscribeTrades(endpointSptr->environment, endpointSptr->market, pair);
                }
            }
            else
            {
                QString errorDescription = responseObject.value("msg").toVariant().toString();
                recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 public stream %3 unsubscription from trades for pair %4 failed: Error code %5: %6").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), pair.toString()).arg(code).arg(errorDescription));
            }
        };
        sendWebSocketStreamRequest(params, responseHandler, *endpointSptr);
    }
    break;
    default:
        return false;
    }
    return true;
}

bool BingX::attemptPublicStreamCandleSubscription(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr, CandleID candleID)
{
    QWeakPointer<WebSocketPublicDataStreamEndpoint> endpointWeakPtr {endpointSptr};
    auto market = endpointSptr->market;
    switch (market) {
    case MarketType::Spot:
    {
        auto &rateLimit = endpointSptr->messageRateLimit;
        if(!rateLimit->canUseLimit(1))
            return false;
        rateLimit->useLimit(1);
        recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 public stream %3 subscribing to candles for pair %4 timeframe %5").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)));
        QHash<QString, QString> params;
        params["reqType"] = "sub";
        params["dataType"] = QStringLiteral("%1@kline_%2").arg(getSymbolStringForPair(candleID.tradingPair), getTimeframeString(candleID.timeframe));
        auto responseHandler = [=, this](const QJsonDocument &response) {
            auto endpointSptr = endpointWeakPtr.lock();
            if(!endpointSptr)
                return;
            QJsonObject responseObject = response.object();
            int code = responseObject.value("code").toVariant().toInt();
            if(code == 0)
            {
                recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 subscription to candles for pair %4 timeframe %5 successful").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)));
                endpointSptr->candleSubscriptionsRequired.remove(candleID);
                endpointSptr->subscribedCandles.insert(candleID);
                checkPublicStreamAllSubscriptionsFinished(endpointSptr);
                if(!candleSubscriptions[endpointSptr->environment][endpointSptr->market].contains(candleID))
                {
                    candleSubscriptions[endpointSptr->environment][endpointSptr->market].insert(candleID);
                    unSubscribeCandles(endpointSptr->environment, endpointSptr->market, candleID);
                }
            }
            else
            {
                QString errorDescription = responseObject.value("msg").toVariant().toString();
                recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 public stream %3 subscription to candles for pair %4 timeframe %5 failed: Error code %6: %7").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)).arg(code).arg(errorDescription));
            }
        };
        sendWebSocketStreamRequest(params, responseHandler, *endpointSptr);
    }
    break;
    default:
        return false;
    }
    return true;
}

bool BingX::attemptPublicStreamCandleUnsubscription(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr, CandleID candleID)
{
    QWeakPointer<WebSocketPublicDataStreamEndpoint> endpointWeakPtr {endpointSptr};
    auto market = endpointSptr->market;
    switch (market) {
    case MarketType::Spot:
    {
        auto &rateLimit = endpointSptr->messageRateLimit;
        if(!rateLimit->canUseLimit(1))
            return false;
        rateLimit->useLimit(1);
        recordLog(Logger::Gray, Logger::Operational, QStringLiteral("Environment %1 market %2 public stream %3 unsubscribing from candles for pair %4 timeframe %5").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)));
        QHash<QString, QString> params;
        params["reqType"] = "unsub";
        params["dataType"] = QStringLiteral("%1@kline_%2").arg(getSymbolStringForPair(candleID.tradingPair), getTimeframeString(candleID.timeframe));
        auto responseHandler = [=, this](const QJsonDocument &response) {
            auto endpointSptr = endpointWeakPtr.lock();
            if(!endpointSptr)
                return;
            QJsonObject responseObject = response.object();
            int code = responseObject.value("code").toVariant().toInt();
            if(code == 0)
            {
                recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 unsubscription from candles for pair %4 timeframe %5 successful").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)));
                endpointSptr->candleUnsubscriptionsRequired.remove(candleID);
                endpointSptr->subscribedCandles.remove(candleID);
                checkPublicStreamAllUnsubscriptionsFinished(endpointSptr);
                if(candleSubscriptions[endpointSptr->environment][endpointSptr->market].contains(candleID))
                {
                    candleSubscriptions[endpointSptr->environment][endpointSptr->market].remove(candleID);
                    subscribeCandles(endpointSptr->environment, endpointSptr->market, candleID);
                }
            }
            else
            {
                QString errorDescription = responseObject.value("msg").toVariant().toString();
                recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 public stream %3 unsubscription from candles for pair %4 timeframe %5 failed: Error code %6: %7").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(MarketType::Spot), endpointSptr->url.toDisplayString(), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe)).arg(code).arg(errorDescription));
            }
        };
        sendWebSocketStreamRequest(params, responseHandler, *endpointSptr);
    }
    break;
    default:
        return false;
    }
    return true;
}

QString BingX::getSymbolStringForPair(const TradingPair &pair)
{
    return QStringLiteral("%1-%2").arg(pair.baseCurrency.nameString, pair.quoteCurrency.nameString);
}

QString BingX::getTimeframeString(const Timeframe::TimeframeEnum &timeframe)
{
    switch (timeframe) {
    case Timeframe::Min1:
        return "1min";
        break;
    case Timeframe::Min3:
        return "3min";
        break;
    case Timeframe::Min5:
        return "5min";
        break;
    case Timeframe::Min15:
        return "15min";
        break;
    case Timeframe::Min30:
        return "30min";
        break;
    case Timeframe::Hour1:
        return "60min";
        break;
    case Timeframe::Hour2:
        return "2hour";
        break;
    case Timeframe::Hour4:
        return "4hour";
        break;
    case Timeframe::Hour6:
        return "6hour";
        break;
    case Timeframe::Hour8:
        return "8hour";
        break;
    case Timeframe::Hour12:
        return "12hour";
        break;
    case Timeframe::Day1:
        return "1day";
        break;
    case Timeframe::Day3:
        return "3day";
        break;
    case Timeframe::Week1:
        return "1week";
        break;
    case Timeframe::Month1:
        return "1mon";
        break;
    default:
        return QString();
    }
}

void BingX::fillTimeframeStringToEnumHash()
{
    timeframeStringToEnumHash["1min"] = Timeframe::Min1;
    timeframeStringToEnumHash["3min"] = Timeframe::Min3;
    timeframeStringToEnumHash["5min"] = Timeframe::Min5;
    timeframeStringToEnumHash["15min"] = Timeframe::Min15;
    timeframeStringToEnumHash["30min"] = Timeframe::Min30;
    timeframeStringToEnumHash["60min"] = Timeframe::Hour1;
    timeframeStringToEnumHash["2hour"] = Timeframe::Hour2;
    timeframeStringToEnumHash["4hour"] = Timeframe::Hour4;
    timeframeStringToEnumHash["6hour"] = Timeframe::Hour6;
    timeframeStringToEnumHash["8hour"] = Timeframe::Hour8;
    timeframeStringToEnumHash["12hour"] = Timeframe::Hour12;
    timeframeStringToEnumHash["1day"] = Timeframe::Day1;
    timeframeStringToEnumHash["3day"] = Timeframe::Day3;
    timeframeStringToEnumHash["1week"] = Timeframe::Week1;
    timeframeStringToEnumHash["1mon"] = Timeframe::Month1;
}

bool BingX::checkAndConsumeGroupLimit(quint32 group, quint32 weight)
{
    if(!groupRateLimits.contains(group))
        return false;
    auto &rateLimitObject = groupRateLimits[group];
    if(!rateLimitObject->canUseLimit(weight))
        return false;
    rateLimitObject->useLimit(weight);
    return true;
}

QString BingX::getSymbol(const TradingPair &pair)
{
    return pairInfos.contains(pair) ? pairInfos[pair].symbol : QStringLiteral("%1-%2").arg(pair.baseCurrency.nameString, pair.quoteCurrency.nameString);
}
