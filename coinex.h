#ifndef COINEX_H
#define COINEX_H

#include <QObject>
#include <QMetaEnum>
#include <QtGlobal>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonObject>
#include <QJsonArray>
#include <QHash>
#include <QHashIterator>
#include <QMap>
#include <QMapIterator>
#include <QWebSocket>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrl>
#include <QUrlQuery>
#include <QMessageAuthenticationCode>
#include <QSharedPointer>
#include <QWeakPointer>
#include <QString>
#include <QStringLiteral>
#include <QScopedPointer>
#include <QUuid>

#include "IBroker.h"
#include "logger.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "HTTPRequestType.h"
#include "BrokerAPIRequestSecurityType.h"
#include "BrokerAccountCredentials.h"
#include "RateLimit.h"
#include "BrokerEndpoint.h"
#include "requestmanager.h"
#include "CoinExSpotOrderUpdateReport.h"
#include "RateLimit.h"
#include "coinexspotorder.h"

class CoinEx : public IBroker
{
    Q_OBJECT
    CoinEx();
public:
    ~CoinEx() {}

    BrokerType::BrokerTypeEnum brokerType() const;
    void requestCandleData(QObject *recipientContext, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, QDateTime startTime, QDateTime endTime, quint32 limit);
    quint32 candleDataRequestBatchMax(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market);
    double takerFee(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market);

    bool isTradeable(const TradingPair &pair);
    double pairPriceStep(const TradingPair &pair);
    double pairBaseQuantityStep(const TradingPair &pair);
    double pairMinNotional(const TradingPair &pair);
    double pairMaxNotional(const TradingPair &pair);
    void placeSpotOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, QSharedPointer<CoinExSpotOrder> spotOrder);

signals:
    void spotOrderUpdateReport(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, CoinExSpotOrderUpdateReport report);

public slots:
    void openPrivateStream(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market);
    void getPairInfos(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market);
    void subscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair);
    void unSubscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair);
    void subscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID);
    void unSubscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID);
    void fetchAllBalances(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market);

private:
    Logger::LogSeverity logDepth {Logger::Gray};
    Logger *m_logger {Logger::instance()};
    inline void recordLog(const Logger::LogSeverity &severity, const Logger::LogCategory &category, const QString &message) const
    {
        m_logger->recordLog(Logger::LogDetails("CoinEx", severity, category, message));
    }
    RequestManager requestManager {this};
    quint64 idInteger {0};
    inline QString fetchUniqueID()
    {
        return QStringLiteral("%1").arg(++idInteger);
    }
    struct WebSocketEndpoint : public BrokerEndpoint
    {
        WebSocketEndpoint(QUrl url) : BrokerEndpoint{url} {}
        WebSocketEndpoint() {}
        QWebSocket webSocketConnection;
        QTimer reconnectTimer;
        QSharedPointer<RateLimit> messageRateLimit;
        RequestManager webSocketRequestManager;
    };
    int webSocketStreamMessageLimitIntervalMS {1000};
    quint32 webSocketStreamMessageLimitAmount {4};
    template<typename T>
    struct SubscriptionDetails {
        QSet<T> subscriptionsRequired;
        QSet<T> unsubscriptionsRequired;
        QSet<T> subscribedOnes;
    };
    struct WebSocketPublicDataStreamEndpoint : public WebSocketEndpoint
    {
        WebSocketPublicDataStreamEndpoint(QUrl url) : WebSocketEndpoint{url} {}
        WebSocketPublicDataStreamEndpoint() {}
        QTimer subscriptionTimer;
        QTimer unsubscriptionTimer;
        SubscriptionDetails<TradingPair> tradeSubscriptionDetails;
        SubscriptionDetails<CandleID> candleSubscriptionDetails;
    };
    struct WebSocketPrivateStreamEndpoint : public WebSocketEndpoint
    {
        WebSocketPrivateStreamEndpoint(QUrl url) : WebSocketEndpoint{url} {}
        WebSocketPrivateStreamEndpoint() {}
        // QByteArray listenKey;
        // QTimer extendListenKeyTimer;
    };
    struct BrokerAccountDetails
    {
        BrokerEnvironment::BrokerEnvironmentEnum environment;
        BrokerAccountCredentials credentials;
        bool privateSpotStreamRequired {false};
        QScopedPointer<WebSocketPrivateStreamEndpoint> privateSpotWebSocket;
    };
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<BrokerAccountCredentials, QSharedPointer<BrokerAccountDetails> > > managedBrokerAccounts;
    void handleSpotPrivateStreamBinaryMessageReceived(BrokerAccountDetails *account, const QByteArray &message);
    void sendWebSocketRequest(QHash<QString, QString> params, std::function<void (QJsonDocument)> responseHandler, WebSocketEndpoint &webSocketEndpointObject);
    inline QSharedPointer<BrokerAccountDetails>& createAndReturnBrokerAccountObject(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials);
    void prepareAndSendAPIRequest(QObject *requester, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, QString requestDisplayName, QString apiRESTRequestEndpoint, HTTPRequestType::HTTPRequestTypeEnum apiRESTHTTPRequestType, QString apiWebSocketRequestMethod, QMap<QString, QString> parameters, BrokerAPIRequestSecurityType::BrokerAPIRequestSecurityTypeEnum requestSecurityType, std::function<void (int, QJsonObject, QJsonDocument)> responseHandler, QSharedPointer<BrokerAccountDetails> associatedBrokerAccount = QSharedPointer<BrokerAccountDetails>(), quint32 orderRateCount = 0, int timeout = -1);
    void sendAPIRequest(QObject *requester, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, QString requestDisplayName, QString apiRESTRequestEndpoint, HTTPRequestType::HTTPRequestTypeEnum apiRESTHTTPRequestType, QString apiWebSocketRequestMethod, QMap<QString, QString> parameters, BrokerAPIRequestSecurityType::BrokerAPIRequestSecurityTypeEnum requestSecurityType, std::function<void (QUrl, int, QJsonObject, QJsonDocument, QHash<int, QPair<quint32, quint32> >, QHash<int, QPair<quint32, quint32> >)> responseHandler, QSharedPointer<BrokerAccountDetails> associatedBrokerAccount = QSharedPointer<BrokerAccountDetails>(), quint32 orderRateCount = 0, int timeout = -1);
    bool processRequestAPIResponseHeaders(QUrl endpointUrl, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, int statusCode, QJsonObject errorObject, QJsonDocument response, QHash<int, QPair<quint32, quint32> > returnedWeightRateLimits, QSharedPointer<BrokerAccountDetails> associatedBrokerAccount, QHash<int, QPair<quint32, quint32> > returnedOrderRateLimits);
    // find the best one outside this class and set the result here
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, BrokerEndpoint> > restEndpoints;
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, BrokerEndpoint> > publicWebSocketStreamEndpoints;
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, BrokerEndpoint> > privateWebSocketStreamEndpoints;
    // these are actual websockets that should remain open for receiving data from exchange
    inline QUuid getUniquePublicWSID(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market) {
        const auto &targetPublicWebSocketStreamHash = publicWebSocketStreams[environment][market].streamsHash;
        QUuid id;
        do {
            id = QUuid::createUuid();
        } while (targetPublicWebSocketStreamHash.contains(id));
        return id;
    }
    struct PublicWebSocketPack {
        QHash<QUuid, QScopedPointer<WebSocketPublicDataStreamEndpoint> > streamsHash;
        QMap<quint32, QSet<QUuid> > idsSortedBySubscriptionCount;
        QHash<TradingPair, QUuid> tradeSubscriptionToIDHash;
        QHash<CandleID, QUuid> candleSubscriptionToIDHash;
    };
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, PublicWebSocketPack > > publicWebSocketStreams;
    QUuid initializeNewPublicStreamEndpoint(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market);
    void handleSpotPublicStreamBinaryMessageReceived(const WebSocketPublicDataStreamEndpoint &endpoint, const QByteArray &message);
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSet<TradingPair> > > tradeSubscriptions;
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSet<CandleID> > > candleSubscriptions;
    void attemptPublicStreamSubscriptions(WebSocketPublicDataStreamEndpoint *endpoint);
    void attemptPublicStreamUnsubscriptions(WebSocketPublicDataStreamEndpoint *endpoint);
    void checkPublicStreamAllSubscriptionsFinished(WebSocketPublicDataStreamEndpoint *endpointSptr);
    void checkPublicStreamAllUnsubscriptionsFinished(WebSocketPublicDataStreamEndpoint *endpointSptr);
    bool attemptPublicStreamTradeSubscription(WebSocketPublicDataStreamEndpoint *endpointSptr, const TradingPair &pair);
    bool attemptPublicStreamTradeUnsubscription(WebSocketPublicDataStreamEndpoint *endpointSptr, const TradingPair &pair);
    bool attemptPublicStreamCandleSubscription(WebSocketPublicDataStreamEndpoint *endpointSptr, const CandleID &candleID);
    bool attemptPublicStreamCandleUnsubscription(WebSocketPublicDataStreamEndpoint *endpointSptr, const CandleID &candleID);
    inline QString getSymbolStringForPair(const TradingPair &pair);
    inline QString getTimeframeString(const Timeframe::TimeframeEnum &timeframe);
    QHash<QString, Timeframe::TimeframeEnum> timeframeStringToEnumHash;
    void fillTimeframeStringToEnumHash();
    QNetworkAccessManager networkAccessManager {this};
    QHash<MarketType::MarketTypeEnum, qint64> m_candleCountLimitPerRequest;
    QHash<MarketType::MarketTypeEnum, QSet<quint64> > m_supportedCandleHistoryRequestTimeframes;
    QHash<MarketType::MarketTypeEnum, QSet<quint64> > m_supportedCandleStreamTimeframes;
    struct PairInfo {
        QString symbol;
        double priceStep;
        double baseQuantityStep;
        double minNotional;
        double maxNotional;
    };
    inline bool checkAndConsumeGroupLimit(quint32 group, quint32 weight = 1);
    QHash<quint32, QSharedPointer<RateLimit> > groupRateLimits = []() {
        QHash<quint32, QSharedPointer<RateLimit> > result;
        // result[1].reset(new RateLimit {10000, 99});
        result[1].reset(new RateLimit {1000, 5});
        // result[2].reset(new RateLimit {10000, 999});
        result[2].reset(new RateLimit {1000, 50});
        // result[3].reset(new RateLimit {10000, 999});
        result[3].reset(new RateLimit {1000, 50});
        return result;
    }();
    QHash<TradingPair, PairInfo> pairInfos;
    QSet<TradingPair> tradeablePairs;
    inline QString getSymbol(const TradingPair &pair);
};

#endif // COINEX_H
