#include <QGuiApplication>
#include <QQmlApplicationEngine>
// #include <QNetworkProxyFactory>

#include "logger.h"
#include "bingx.h"
#include "manager.h"
#include "ta_common.h"

int main(int argc, char *argv[])
{
    qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));
    // QNetworkProxyFactory::setUseSystemConfiguration(true);

    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("appCTS_qml", "Main");

    Logger::initialize();
    TA_Initialize();


    // QNetworkAccessManager networkAccessManager;
    // QNetworkRequest request;
    // QUrl requestUrl {"https://open-api.bingx.com"};
    // requestUrl.setPath(requestUrl.path().append("/openApi/spot/v1/common/symbols"));
    // QUrlQuery urlQuery;
    // urlQuery.addQueryItem("timestamp", QStringLiteral("%1").arg(QDateTime::currentMSecsSinceEpoch()));
    // request.setUrl(requestUrl);
    // QNetworkReply *reply;
    // reply = networkAccessManager.get(request);
    // QObject::connect(reply, &QNetworkReply::errorOccurred, &networkAccessManager, [&](QNetworkReply::NetworkError code) {
    //     reply->deleteLater();
    //     qDebug() << QStringLiteral("failed on network reply with code %1: %2").arg(code).arg(reply->errorString());
    // });
    // QObject::connect(reply, &QNetworkReply::finished, &networkAccessManager, [&]() {
    //     reply->deleteLater();
    //     if(reply->error() != QNetworkReply::NoError)
    //         return;
    //     QVariant statusCodeVariant = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
    //     if(!statusCodeVariant.isValid())
    //     {
    //         qDebug() << QStringLiteral("network reply doesn't have http return code data");
    //         return;
    //     }
    //     int statusCode;
    //     statusCode = statusCodeVariant.toInt();
    //     qDebug() << "statusCode: " << statusCode;
    //     QJsonDocument response = QJsonDocument::fromJson(reply->readAll());
    //     qDebug() << "response:";
    //     qDebug().noquote() << response.toJson();
    // });


    BingX bingx;
    // BrokerAccountCredentials credentials {"JnPW2jkWUZ2YLV4PNSOh7t0gxXtM6tbkcdxOmpJyEej2Cu75L3f84ZhroCPJvJfcM4ShULB2ZAWHIu1dsw", "wz5rhBbhO3u02mpG9FxiGtDlmjXa209NFqUsGeMZHrG123Wf0EiNV5s4HhB48VbHr5t7IOQG2EpBHoeWlxHPTg"};
    // QTimer::singleShot(0, &bingx, [&]() {
    //     bingx.openPrivateStream(BrokerEnvironment::MainNet, credentials, MarketType::Spot);
    // });
    // QTimer::singleShot(10000, &bingx, [&]() {
    //     bingx.extendPrivateStreamListenKey(BrokerEnvironment::MainNet, credentials, MarketType::Spot);
    // });
    // QTimer::singleShot(0, &bingx, [&]() {
    //     TradingPair pair {Currency {CurrencyName::BTC}, Currency {CurrencyName::USDT}};
    //     bingx.subscribeTrades(BrokerEnvironment::MainNet, MarketType::Spot, pair);
    //     bingx.subscribeCandles(BrokerEnvironment::MainNet, MarketType::Spot, CandleID {pair, TimeFrame::Min1});
    // });
    // QTimer::singleShot(0, &bingx, [&]() {
    //     bingx.fetchAllBalances(BrokerEnvironment::MainNet, credentials, MarketType::Spot);
    // });

    // QTimer::singleShot(0, &bingx, [&]() {
    //     bingx.getPairInfos(BrokerEnvironment::MainNet, MarketType::Spot);
    // });

    // QTimer::singleShot(0, &bingx, [&]() {
    //     bingx.requestLatestCandleData(static_cast<QObject *>(&bingx), QWeakPointer<ICandleHistoryDigest>(), BrokerEnvironment::MainNet, MarketType::Spot, CandleID {TradingPair {Currency {CurrencyName::BTC}, Currency {CurrencyName::USDT}}, TimeFrame::Min1}, 1000);
    // });


    QSharedPointer<Manager> manager {new Manager};
    TradingPair tradingPair {Currency {CurrencyName::BTC}, Currency {CurrencyName::USDT}};
    manager->enableStrategy(StrategyType::Channel, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, tradingPair);

    // UserAccountCredentials userAccountCredentials {"1", "BingX MainNet test account"};
    // manager->addUserAccount(userAccountCredentials);
    // auto userAccount = manager->userAccount(userAccountCredentials);
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Channel, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, tradingPair);

    // BrokerAccountCredentials brokerAccountCredentials {"JnPW2jkWUZ2YLV4PNSOh7t0gxXtM6tbkcdxOmpJyEej2Cu75L3f84ZhroCPJvJfcM4ShULB2ZAWHIu1dsw", "wz5rhBbhO3u02mpG9FxiGtDlmjXa209NFqUsGeMZHrG123Wf0EiNV5s4HhB48VbHr5t7IOQG2EpBHoeWlxHPTg"};
    // userAccount->addBrokerAccount(BrokerType::BingX, BrokerEnvironment::MainNet, brokerAccountCredentials);
    // auto brokerAccount = userAccount->brokerAccount(BrokerType::BingX, BrokerEnvironment::MainNet, brokerAccountCredentials);

    auto result = app.exec();
    TA_Shutdown();
    return result;
}
