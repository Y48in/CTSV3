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

class CoinExSpotShortRateLimitGroup : public QObject
{
    Q_OBJECT
public:
    enum CoinExSpotShortRateLimitGroupEnum {
        PlaceAndModifySpotOrder,
        CancelSpotOrder,
        BatchPlaceOrder,
        BatchCancelSpotOrder,
        GetSpotOrderStatus,
        GetSpotOrderHistory,
        ModifySpotAccount,
        GetSpotAccountStatus,
        GetSpotAccountRecord
    };
    Q_ENUM(CoinExSpotShortRateLimitGroupEnum)
};

class CoinExFutureShortRateLimitGroup : public QObject
{
    Q_OBJECT
public:
    enum CoinExFutureShortRateLimitGroupEnum {
        FuturesOrderPlacementModificationAndPositionAdjustment,
        CancelFuturesOrder,
        BatchPlaceOrder,
        BatchCancelFuturesOrders,
        QueryFuturesOrder,
        QueryFuturesOrderHistory,
        QueryFuturesAccount
    };
    Q_ENUM(CoinExFutureShortRateLimitGroupEnum)
};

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
    static constexpr int webSocketStreamMessageLimitIntervalMS {1000};
    static constexpr quint32 webSocketStreamMessageLimitAmount {9};
    template<typename T>
    struct SubscriptionDetails {
        QSet<T> subscriptionsRequired;
        QSet<T> unsubscriptionsRequired;
        QSet<T> subscribedOnes;
    };
    static constexpr int webSocketStreamMaxSubscriptionCountPerConnection {-1};
    struct WebSocketPublicDataStreamEndpoint : public WebSocketEndpoint
    {
        WebSocketPublicDataStreamEndpoint(QUrl url) : WebSocketEndpoint{url} {}
        WebSocketPublicDataStreamEndpoint() {}
        QTimer subscriptionTimer;
        QTimer unsubscriptionTimer;
        SubscriptionDetails<TradingPair> tradeSubscriptionDetails;
        // SubscriptionDetails<CandleID> candleSubscriptionDetails;
    };
    struct WebSocketPrivateStreamEndpoint : public WebSocketEndpoint
    {
        WebSocketPrivateStreamEndpoint(QUrl url) : WebSocketEndpoint{url} {}
        WebSocketPrivateStreamEndpoint() {}
        QTimer signTimer;
    };
    struct PrivateStreamPack {
        bool streamRequired {false};
        WebSocketPrivateStreamEndpoint webSocket;
    };
    struct BrokerAccountDetails
    {
        BrokerEnvironment::BrokerEnvironmentEnum environment;
        BrokerAccountCredentials credentials;
        QHash<MarketType::MarketTypeEnum, QSharedPointer<PrivateStreamPack> > privateStreams;
    };
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<BrokerAccountCredentials, QSharedPointer<BrokerAccountDetails> > > managedBrokerAccounts;
    void handleSpotPrivateStreamBinaryMessageReceived(const QSharedPointer<BrokerAccountDetails> &account, const QByteArray &message);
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
        QHash<QUuid, QSharedPointer<WebSocketPublicDataStreamEndpoint> > streamsHash;
        QMap<quint32, QSet<QUuid> > idsSortedBySubscriptionCount;
        QHash<TradingPair, QUuid> tradeSubscriptionToIDHash;
        // QHash<CandleID, QUuid> candleSubscriptionToIDHash;
    };
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, PublicWebSocketPack > > publicWebSocketStreams;
    QUuid initializeNewPublicStreamEndpoint(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market);
    void handleSpotPublicStreamBinaryMessageReceived(const WebSocketPublicDataStreamEndpoint &endpoint, const QByteArray &message);
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSet<TradingPair> > > tradeSubscriptions;
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<CandleID, QSharedPointer<QTimer> > > > candleSubscriptionEmulatorTimers;
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSet<CandleID> > > candleSubscriptions;
    void attemptPublicStreamSubscriptions(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr);
    void attemptPublicStreamUnsubscriptions(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr);
    void checkPublicStreamAllSubscriptionsFinished(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr);
    void checkPublicStreamAllUnsubscriptionsFinished(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr);
    QNetworkAccessManager networkAccessManager {this};
    // QHash<MarketType::MarketTypeEnum, QSet<quint64> > m_supportedCandleHistoryRequestTimeframes;
    // QHash<MarketType::MarketTypeEnum, QSet<quint64> > m_supportedCandleStreamTimeframes;
    // struct PairInfo {
    //     QString symbol;
    //     double priceStep;
    //     double baseQuantityStep;
    //     double minNotional;
    //     double maxNotional;
    // };
    inline bool checkAndConsumeSpotUserShortGroupLimit(CoinExSpotShortRateLimitGroup::CoinExSpotShortRateLimitGroupEnum group, quint32 weight = 1);
    QHash<quint32, QSharedPointer<RateLimit> > spotGroupShortRateLimits = []() {
        QHash<quint32, QSharedPointer<RateLimit> > result;
        result[CoinExSpotShortRateLimitGroup::PlaceAndModifySpotOrder].reset(new RateLimit {1000, 29});
        result[CoinExSpotShortRateLimitGroup::CancelSpotOrder].reset(new RateLimit {1000, 59});
        result[CoinExSpotShortRateLimitGroup::BatchPlaceOrder].reset(new RateLimit {1000, 9});
        result[CoinExSpotShortRateLimitGroup::BatchCancelSpotOrder].reset(new RateLimit {1000, 39});
        result[CoinExSpotShortRateLimitGroup::GetSpotOrderStatus].reset(new RateLimit {1000, 49});
        result[CoinExSpotShortRateLimitGroup::GetSpotOrderHistory].reset(new RateLimit {1000, 9});
        result[CoinExSpotShortRateLimitGroup::ModifySpotAccount].reset(new RateLimit {1000, 9});
        result[CoinExSpotShortRateLimitGroup::GetSpotAccountStatus].reset(new RateLimit {1000, 9});
        result[CoinExSpotShortRateLimitGroup::GetSpotAccountRecord].reset(new RateLimit {1000, 9});
        return result;
    }();
    inline bool checkAndConsumeFutureUserShortGroupLimit(CoinExFutureShortRateLimitGroup::CoinExFutureShortRateLimitGroupEnum group, quint32 weight = 1);
    QHash<quint32, QSharedPointer<RateLimit> > futureGroupShortRateLimits = []() {
        QHash<quint32, QSharedPointer<RateLimit> > result;
        result[CoinExFutureShortRateLimitGroup::FuturesOrderPlacementModificationAndPositionAdjustment].reset(new RateLimit {1000, 19});
        result[CoinExFutureShortRateLimitGroup::CancelFuturesOrder].reset(new RateLimit {1000, 39});
        result[CoinExFutureShortRateLimitGroup::BatchPlaceOrder].reset(new RateLimit {1000, 9});
        result[CoinExFutureShortRateLimitGroup::BatchCancelFuturesOrders].reset(new RateLimit {1000, 19});
        result[CoinExFutureShortRateLimitGroup::QueryFuturesOrder].reset(new RateLimit {1000, 49});
        result[CoinExFutureShortRateLimitGroup::QueryFuturesOrderHistory].reset(new RateLimit {1000, 9});
        result[CoinExFutureShortRateLimitGroup::QueryFuturesAccount].reset(new RateLimit {1000, 9});
        return result;
    }();
    RateLimit ipRateLimit {1000, 400};
    inline bool checkAndConsumeIPRateLimit(quint32 weight) {
        if(!ipRateLimit.canUseLimit(weight))
            return false;
        ipRateLimit.useLimit(weight);
        return true;
    }
    inline QString getSymbol(const TradingPair &pair);
    inline QString getTimeframeString(const Timeframe::TimeframeEnum &timeframe);
    QHash<QString, Timeframe::TimeframeEnum> timeframeStringToEnumHash;
    void fillTimeframeStringToEnumHash();
    // QHash<TradingPair, PairInfo> pairInfos;
    // QSet<TradingPair> tradeablePairs;
    // inline QString getSymbol(const TradingPair &pair);
};

#endif // COINEX_H
