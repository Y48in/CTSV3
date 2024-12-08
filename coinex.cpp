#include "coinex.h"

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
        initForMarket(MarketType::Future);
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
        initForMarket(MarketType::Future, QUrl("wss://socket.coinex.com/v2/futures"));
    }
    {
        auto initForMarket = [&](MarketType::MarketTypeEnum market, QUrl url) {
            endpoint.environment = BrokerEnvironment::MainNet;
            endpoint.market = market;
            endpoint.url = url;
            privateWebSocketStreamEndpoints[endpoint.environment][endpoint.market] = endpoint;
        };
        initForMarket(MarketType::Spot, QUrl("wss://socket.coinex.com/v2/spot"));
        initForMarket(MarketType::Future, QUrl("wss://socket.coinex.com/v2/futures"));
    }
}


BrokerType::BrokerTypeEnum CoinEx::brokerType() const
{
    return BrokerType::CoinEx;
}

void CoinEx::requestCandleData(QObject *recipientContext, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, QDateTime startTime, QDateTime endTime, quint32 limit)
{
}

quint32 CoinEx::candleDataRequestBatchMax(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market)
{
}

double CoinEx::takerFee(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market)
{
    switch (market) {
    case MarketType::Spot: return 0.002;
    default:
        return 0;
    }
}

bool CoinEx::isTradeable(const TradingPair &pair)
{

}

double CoinEx::pairPriceStep(const TradingPair &pair)
{

}

double CoinEx::pairBaseQuantityStep(const TradingPair &pair)
{

}

double CoinEx::pairMinNotional(const TradingPair &pair)
{

}

double CoinEx::pairMaxNotional(const TradingPair &pair)
{

}

void CoinEx::openPrivateStream(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market)
{
}

void CoinEx::getPairInfos(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market)
{
}

void CoinEx::subscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
}

void CoinEx::unSubscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
}

void CoinEx::subscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID)
{
}

void CoinEx::unSubscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID)
{
}

void CoinEx::fetchAllBalances(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market)
{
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
    QObject::connect(&endpointSptr->subscriptionTimer, &QTimer::timeout, this, [=, this]() {
        auto &endpointSptr = publicWebSocketStreams[environment][market][newID];
        attemptPublicStreamSubscriptions(endpointSptr.get());
    });
    endpointSptr->unsubscriptionTimer.setInterval(webSocketStreamMessageLimitIntervalMS);
    QObject::connect(&endpointSptr->unsubscriptionTimer, &QTimer::timeout, this, [=, this]() {
        auto &endpointSptr = publicWebSocketStreams[environment][market][newID];
        attemptPublicStreamUnsubscriptions(endpointSptr.get());
    });
    auto openWebSocket = [=, this]() {
        auto &endpointSptr = publicWebSocketStreams[environment][market][newID];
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
        auto &endpointSptr = publicWebSocketStreams[environment][market][newID];
        recordLog(Logger::Gray, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 pong received: %4ms").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString()).arg(elapsedTime));
        endpointSptr->latencyMS = elapsedTime;
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::errorOccurred, this, [=, this](QAbstractSocket::SocketError error) {
        auto &endpointSptr = publicWebSocketStreams[environment][market][newID];
        recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 error code %4: %5").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString()).arg(error).arg(endpointSptr->webSocketConnection.errorString()));
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::disconnected, this, [=, this]() {
        auto &endpointSptr = publicWebSocketStreams[environment][market][newID];
        recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 disconnected. reconnecting...").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString()));
        endpointSptr->reconnectTimer.start();
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::connected, this, [=, this]() {
        auto &endpointSptr = publicWebSocketStreams[environment][market][newID];
        endpointSptr->reconnectTimer.stop();
        recordLog(Logger::Green, Logger::Informational, QStringLiteral("Environment %1 market %2 public stream %3 connected").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment),MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString()));
        endpointSptr->subscriptionTimer.start();
        attemptPublicStreamSubscriptions(endpointSptr.get());
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::textMessageReceived, this, [&](const QString &message) {
        auto &endpointSptr = publicWebSocketStreams[environment][market][newID];
        recordLog(Logger::Green, Logger::ProgrammerDebug, QStringLiteral("Environment %1 market %2 public stream %3 text message received: %4").arg(BrokerEnvironment::getStringRepresentation(endpointSptr->environment), MarketType::getStringRepresentation(market), endpointSptr->url.toDisplayString(), message));
    });
    QObject::connect(&endpointSptr->webSocketConnection, &QWebSocket::binaryMessageReceived, this, [=, this](const QByteArray &message) {
        auto &endpointSptr = publicWebSocketStreams[environment][market][newID];
        handleSpotPublicStreamBinaryMessageReceived(endpointSptr, message);
    });
    openWebSocket();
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
