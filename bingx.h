#ifndef BINGX_H
#define BINGX_H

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
#include "BingXSpotOrderUpdateReport.h"
#include "RateLimit.h"
#include "bingxspotorder.h"

class BingX : public IBroker
{
    Q_OBJECT
    Q_DISABLE_COPY(BingX)
    BingX();
public:
    ~BingX() {}
    static QSharedPointer<BingX> instance()
    {
        // for multi-thread
        // static QMutex mutex;
        // QMutexLocker locker(&mutex);

        static QSharedPointer<BingX> instance {new BingX};
        return instance;
    }
    BrokerType::BrokerTypeEnum brokerType() const;
    double takerFee(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market);

    bool isTradeable(const TradingPair &pair);
    double pairPriceStep(const TradingPair &pair);
    double pairBaseQuantityStep(const TradingPair &pair);
    double pairMinNotional(const TradingPair &pair);
    double pairMaxNotional(const TradingPair &pair);
    void requestLatestCandleData(QObject *recipientContext, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, quint32 limit);
    void requestCandleData(QObject *recipientContext, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, QDateTime startTime, QDateTime endTime, quint32 limit);
    quint32 candleDataRequestBatchMax(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market);

    void placeSpotOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, QSharedPointer<BingXSpotOrder> spotOrder);

signals:
    void spotOrderUpdateReport(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, BingXSpotOrderUpdateReport report);

public slots:
    void openPrivateStream(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market);
    void extendPrivateStreamListenKey(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market);
    void getPairInfos(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market);
    void subscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair);
    void unSubscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair);
    void subscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID);
    void unSubscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID);

    void fetchAllBalances(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market);

private slots:

private:
    // TODO: record logs using these as showed in requestCandleHistoryData slot
    Logger::LogSeverity logDepth {Logger::Gray};
    QSet<Logger::LogCategory> logCategories {Logger::Informational, Logger::Infrastructural, Logger::Operational, Logger::ProgrammerDebug};
    bool m_verbose {false};
    Logger *m_logger {Logger::instance()};
    inline void recordLog(const Logger::LogSeverity &severity, const Logger::LogCategory &category, const QString &message) const
    {
        m_logger->recordLog(Logger::LogDetails("BingX", severity, category, message));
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
    };
    struct WebSocketStreamEndpoint : public WebSocketEndpoint
    {
        WebSocketStreamEndpoint(QUrl url) : WebSocketEndpoint{url} {}
        WebSocketStreamEndpoint() {}
        QSharedPointer<RateLimit> messageRateLimit;
        RequestManager webSocketRequestManager;
    };
    int webSocketStreamMessageLimitIntervalMS {1000};
    quint32 webSocketStreamMessageLimitAmount {9};
    struct WebSocketPublicDataStreamEndpoint : public WebSocketStreamEndpoint
    {
        WebSocketPublicDataStreamEndpoint(QUrl url) : WebSocketStreamEndpoint{url} {}
        WebSocketPublicDataStreamEndpoint() {}
        QTimer subscriptionTimer;
        QTimer unsubscriptionTimer;
        QSet<TradingPair> tradeSubscriptionsRequired;
        QSet<TradingPair> tradeUnsubscriptionsRequired;
        QSet<TradingPair> subscribedTrades;
        QSet<CandleID> candleSubscriptionsRequired;
        QSet<CandleID> candleUnsubscriptionsRequired;
        QSet<CandleID> subscribedCandles;
    };
    struct WebSocketPrivateStreamEndpoint : public WebSocketStreamEndpoint
    {
        WebSocketPrivateStreamEndpoint(QUrl url) : WebSocketStreamEndpoint{url} {}
        WebSocketPrivateStreamEndpoint() {}
        QByteArray listenKey;
        QTimer extendListenKeyTimer;
    };
    struct BrokerAccountDetails
    {
        BrokerEnvironment::BrokerEnvironmentEnum environment;
        BrokerAccountCredentials credentials;
        bool privateSpotStreamRequired {false};
        WebSocketPrivateStreamEndpoint privateSpotWebSocket;
    };
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<BrokerAccountCredentials, QSharedPointer<BrokerAccountDetails> > > managedBrokerAccounts;
    void handleSpotPrivateStreamBinaryMessageReceived(const QSharedPointer<BrokerAccountDetails> &account, const QByteArray &message);
    void sendWebSocketStreamRequest(QHash<QString, QString> params, std::function<void (QJsonDocument)> responseHandler, WebSocketStreamEndpoint &webSocketEndpointObject);
    inline QSharedPointer<BrokerAccountDetails>& createAndReturnBrokerAccountObject(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials);
    void prepareAndSendAPIRequest(QObject *requester, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, QString requestDisplayName, QString apiRESTRequestEndpoint, HTTPRequestType::HTTPRequestTypeEnum apiRESTHTTPRequestType, QString apiWebSocketRequestMethod, QMap<QString, QString> parameters, BrokerAPIRequestSecurityType::BrokerAPIRequestSecurityTypeEnum requestSecurityType, std::function<void (int, QJsonObject, QJsonDocument)> responseHandler, QSharedPointer<BrokerAccountDetails> associatedBrokerAccount = QSharedPointer<BrokerAccountDetails>(), quint32 orderRateCount = 0, int timeout = -1);
    void sendAPIRequest(QObject *requester, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, QString requestDisplayName, QString apiRESTRequestEndpoint, HTTPRequestType::HTTPRequestTypeEnum apiRESTHTTPRequestType, QString apiWebSocketRequestMethod, QMap<QString, QString> parameters, BrokerAPIRequestSecurityType::BrokerAPIRequestSecurityTypeEnum requestSecurityType, std::function<void (QUrl, int, QJsonObject, QJsonDocument, QHash<int, QPair<quint32, quint32> >, QHash<int, QPair<quint32, quint32> >)> responseHandler, QSharedPointer<BrokerAccountDetails> associatedBrokerAccount = QSharedPointer<BrokerAccountDetails>(), quint32 orderRateCount = 0, int timeout = -1);
    bool processRequestAPIResponseHeaders(QUrl endpointUrl, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, int statusCode, QJsonObject errorObject, QJsonDocument response, QHash<int, QPair<quint32, quint32> > returnedWeightRateLimits, QSharedPointer<BrokerAccountDetails> associatedBrokerAccount, QHash<int, QPair<quint32, quint32> > returnedOrderRateLimits);
    // find the best one outside this class and set the result here
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, BrokerEndpoint> > restEndpoints;
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, BrokerEndpoint> > publicWebSocketStreamEndpoints;
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, BrokerEndpoint> > privateWebSocketStreamEndpoints;
    // these are actual websockets that should remain open for receiving data from exchange
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QSharedPointer<WebSocketPublicDataStreamEndpoint> > spotPublicWebSocketStreams;
    void initializeChosenSpotPublicStreamEndpoint(BrokerEnvironment::BrokerEnvironmentEnum environment);
    void handleSpotPublicStreamBinaryMessageReceived(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpoint, const QByteArray &message);
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSet<TradingPair> > > tradeSubscriptions;
    QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSet<CandleID> > > candleSubscriptions;
    void attemptPublicStreamSubscriptions(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpoint);
    void attemptPublicStreamUnsubscriptions(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpoint);
    void checkPublicStreamAllSubscriptionsFinished(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr);
    void checkPublicStreamAllUnsubscriptionsFinished(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr);
    bool attemptPublicStreamTradeSubscription(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr, TradingPair pair);
    bool attemptPublicStreamTradeUnsubscription(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr, TradingPair pair);
    bool attemptPublicStreamCandleSubscription(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr, CandleID candleID);
    bool attemptPublicStreamCandleUnsubscription(const QSharedPointer<WebSocketPublicDataStreamEndpoint> &endpointSptr, CandleID candleID);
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

#endif // BINGX_H
