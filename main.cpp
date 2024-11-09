// #include <QGuiApplication>
// #include <QQmlApplicationEngine>
#include <QCoreApplication>

// #include <QNetworkProxyFactory>

#include "logger.h"
#include "bingx.h"
#include "manager.h"
#include "ta_common.h"

#include <QVector>
#include <ta_libc.h>
#include <QDebug>

#include <QVector>
#include <ta_libc.h>
#include <QDebug>
#include <QLineF>
#include "ctstester.h"

// void calculateLinearRegression(const QVector<double> &data, int period) {
//     // Prepare output for LINEARREG
//     double *outLinearReg = new double[data.size()];
//     int outBegIdx = 0;
//     int outNbElement = 0;

//     // Calculate LINEARREG
//     auto retCode = TA_STDDEV(0, data.size() - 1, data.constData(), period, 1, &outBegIdx, &outNbElement, outLinearReg);
//     if (retCode != TA_SUCCESS) {
//         qWarning() << "TA-Lib LINEARREG calculation failed";
//     } else {
//         qDebug() << "Linear regression values:";
//         for (int i = 0; i < data.size(); ++i) {
//             qDebug() << outLinearReg[i];
//         }
//     }

//     // Clean up
//     delete[] outLinearReg;
// }

class candleHistoryDigestTest : public QObject, public ICandleHistoryDigest
{
public:
    void candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data)
    {
        qDebug() << "Timeframe: " << candleID.timeframe;
        qDebug() << "pair: " << candleID.tradingPair.toString();
        qDebug() << "first candle open time: " << data.firstKey();
        qDebug() << "first candle open time ms: " << data.firstKey().toMSecsSinceEpoch();
        qDebug() << "last candle open time: " << data.lastKey();
    }
};

int main(int argc, char *argv[])
{
    // qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));
    // QNetworkProxyFactory::setUseSystemConfiguration(true);

    QCoreApplication a(argc, argv);
    // QGuiApplication app(argc, argv);

    // QQmlApplicationEngine engine;
    // QObject::connect(
    //     &engine,
    //     &QQmlApplicationEngine::objectCreationFailed,
    //     &app,
    //     []() { QCoreApplication::exit(-1); },
    //     Qt::QueuedConnection);
    // engine.loadFromModule("appCTS_qml", "Main");

    auto retCode = TA_Initialize();
    if (retCode != TA_SUCCESS) {
        Logger::instance()->recordLog(Logger::LogDetails {"main initialize", Logger::Red, Logger::ProgrammerDebug, QStringLiteral("Failed to initialize TA-lib. return code: %1").arg(retCode)});
        return -1;
    }

    // // Sample candlestick data that includes a bullish engulfing pattern
    // std::vector<double> open = {10.0, 10.5, 10.3, 10.8, 10.6};
    // std::vector<double> high = {10.6, 10.7, 10.5, 11.0, 11.2};
    // std::vector<double> low = {9.8, 10.2, 10.1, 10.5, 10.3};
    // std::vector<double> close = {10.4, 10.3, 10.9, 10.7, 11.1};  // 10.9 engulfs 10.3

    // int startIdx = 0;
    // int endIdx = open.size() - 1;
    // int outBegIdx, outNBElement;
    // std::vector<int> outInteger(endIdx - startIdx + 1);

    // // Call the function
    // retCode = TA_CDLENGULFING(
    //     startIdx, endIdx,
    //     open.data(), high.data(), low.data(), close.data(),
    //     &outBegIdx, &outNBElement, outInteger.data()
    //     );


    // qDebug() << "asd";
    // qDebug() << outNBElement;
    // qDebug() << outBegIdx;
    // for (int i = 0; i < outNBElement; i++) {
    //     qDebug() << "at " << i << ": " << outInteger[i + outBegIdx];
    // }
    // // Check the return code for success
    // if (retCode == TA_SUCCESS) {
    //     for (int i = 0; i < outNBElement; i++) {
    //         int pattern = outInteger[i + outBegIdx];
    //         if (pattern == 100)
    //             qDebug() << "Bullish Engulfing at index " << (i + outBegIdx);
    //         else if (pattern == -100)
    //             qDebug() << "Bearish Engulfing at index " << (i + outBegIdx);
    //     }
    // } else {
    //     qDebug() << "Error: TA-Lib function returned code " << retCode;
    // }
    // return 0;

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


    // BingX bingx;
    // QTimer::singleShot(0, &bingx, [&]() {
    //     candleHistoryDigestTest *digest = new candleHistoryDigestTest;
    //     bingx.requestCandleData(digest, BrokerEnvironment::MainNet, MarketType::Spot, CandleID {{CurrencyName::BTC, CurrencyName::USDT}, Timeframe::Hour2}, QDateTime::fromMSecsSinceEpoch(1730952000000), QDateTime::fromMSecsSinceEpoch(1730952000000+Timeframe::getCandleIntervalMS(Timeframe::Hour2)), 1000);
    // });
    // BrokerAccountCredentials credentials {"Ghy1uyUUdusyYrlnvOex4H5swNBJbKXGKuLyNFZAF9sxBMoDDDNgZDXy4LUDKpJ6lHHg94gBWkONlEXy7g", "KMBwP5QCKm8izLvmb0NrfyIsARqACiQ9LhiFjzm5R7fxZvxUxxUOJ5HMok5P6NTV3HITxdxWVIsornhpXZDA"};
    // QTimer::singleShot(0, &bingx, [&]() {
    //     bingx.openPrivateStream(BrokerEnvironment::MainNet, credentials, MarketType::Spot);
    // });
    // QTimer::singleShot(10000, &bingx, [&]() {
    //     bingx.extendPrivateStreamListenKey(BrokerEnvironment::MainNet, credentials, MarketType::Spot);
    // });
    // QTimer::singleShot(0, &bingx, [&]() {
    //     TradingPair pair {Currency {CurrencyName::BTC}, Currency {CurrencyName::USDT}};
    //     bingx.subscribeTrades(BrokerEnvironment::MainNet, MarketType::Spot, pair);
    //     bingx.subscribeCandles(BrokerEnvironment::MainNet, MarketType::Spot, CandleID {pair, Timeframe::Min1});
    // });
    // QTimer::singleShot(0, &bingx, [&]() {
    //     bingx.fetchAllBalances(BrokerEnvironment::MainNet, credentials, MarketType::Spot);
    // });

    // QTimer::singleShot(0, &bingx, [&]() {
    //     bingx.getPairInfos(BrokerEnvironment::MainNet, MarketType::Spot);
    // });

    // QTimer::singleShot(0, &bingx, [&]() {
    //     bingx.requestLatestCandleData(static_cast<QObject *>(&bingx), QWeakPointer<ICandleHistoryDigest>(), BrokerEnvironment::MainNet, MarketType::Spot, CandleID {TradingPair {Currency {CurrencyName::BTC}, Currency {CurrencyName::USDT}}, Timeframe::Min1}, 1000);
    // });


    // CTSTester tester;
    // tester.testSpotMarketManagerMultiPairSamePriorityAllInAllOut();
    // return 0;




    QSharedPointer<Manager> manager {new Manager};
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {CurrencyName::BTC, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {CurrencyName::ETH, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {CurrencyName::SOL, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {CurrencyName::BNB, CurrencyName::USDT});
    manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"XRP"}, CurrencyName::USDT});
    manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"DOGE"}, CurrencyName::USDT});
    manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ADA"}, CurrencyName::USDT});
    manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"AVAX"}, CurrencyName::USDT});
    manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"SHIB"}, CurrencyName::USDT});
    manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"LINK"}, CurrencyName::USDT});
    manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"DOT"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"NEAR"}, CurrencyName::USDT});
    // // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"LEO"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"SUI"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"LTC"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"TAO"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"APT"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ICP"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"FET"}, CurrencyName::USDT});
    // // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"KASE"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"POL"}, CurrencyName::USDT});
    // // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"XMR"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"RENDER"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ETC"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"WIF"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"XLM"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"STX"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"OKB"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"IMX"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"AAVE"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"OP"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"FIL"}, CurrencyName::USDT});
    // // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"CRO"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"INJ"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"MNT"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ARB"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"HBAR"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"FTM"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"RUNE"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ATOM"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"SEI"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"GRT"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"BONK"}, CurrencyName::USDT});
    // // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"BGB"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"FLOKI"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"THETA"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"AR"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"TIA"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"HNT"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"PYTH"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"JUP"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"WLD"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ALGO"}, CurrencyName::USDT});
    // // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"MATIC"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ONDO"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"LDO"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"JASMY"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ENA"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"FLOW"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"NOT"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"STRK"}, CurrencyName::USDT});
    // manager->enableStrategy(StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"BEAM"}, CurrencyName::USDT});

    UserAccountCredentials userAccountCredentials {"1", "BingX MainNet test account"};
    manager->addUserAccount(userAccountCredentials);
    auto userAccount = manager->userAccount(userAccountCredentials);
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {CurrencyName::BTC, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {CurrencyName::ETH, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {CurrencyName::SOL, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {CurrencyName::BNB, CurrencyName::USDT});
    manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"XRP"}, CurrencyName::USDT});
    manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"DOGE"}, CurrencyName::USDT});
    manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ADA"}, CurrencyName::USDT});
    manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"AVAX"}, CurrencyName::USDT});
    manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"SHIB"}, CurrencyName::USDT});
    manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"LINK"}, CurrencyName::USDT});
    manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"DOT"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"NEAR"}, CurrencyName::USDT});
    // // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"LEO"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"SUI"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"LTC"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"TAO"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"APT"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ICP"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"FET"}, CurrencyName::USDT});
    // // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"KASE"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"POL"}, CurrencyName::USDT});
    // // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"XMR"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"RENDER"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ETC"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"WIF"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"XLM"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"STX"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"OKB"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"IMX"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"AAVE"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"OP"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"FIL"}, CurrencyName::USDT});
    // // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"CRO"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"INJ"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"MNT"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ARB"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"HBAR"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"FTM"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"RUNE"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ATOM"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"SEI"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"GRT"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"BONK"}, CurrencyName::USDT});
    // // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"BGB"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"FLOKI"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"THETA"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"AR"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"TIA"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"HNT"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"PYTH"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"JUP"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"WLD"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ALGO"}, CurrencyName::USDT});
    // // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"MATIC"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ONDO"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"LDO"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"JASMY"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"ENA"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"FLOW"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"NOT"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"STRK"}, CurrencyName::USDT});
    // manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Pivot, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, {Currency {"BEAM"}, CurrencyName::USDT});

    BrokerAccountCredentials brokerAccountCredentials {"Ghy1uyUUdusyYrlnvOex4H5swNBJbKXGKuLyNFZAF9sxBMoDDDNgZDXy4LUDKpJ6lHHg94gBWkONlEXy7g", "KMBwP5QCKm8izLvmb0NrfyIsARqACiQ9LhiFjzm5R7fxZvxUxxUOJ5HMok5P6NTV3HITxdxWVIsornhpXZDA"};
    userAccount->addBrokerAccount(BrokerType::BingX, BrokerEnvironment::MainNet, brokerAccountCredentials);
    auto brokerAccount = userAccount->brokerAccount(BrokerType::BingX, BrokerEnvironment::MainNet, brokerAccountCredentials);
    const auto &spotBalanceManager = brokerAccount->spotBalanceManager();
    spotBalanceManager->setUseGlobalLimit(true);
    QHash<BalanceLimitType::BalanceLimitTypeEnum, double> globalLimit;
    globalLimit.insert(BalanceLimitType::FractionOfTotalAssets, 0.25);
    spotBalanceManager->setGlobalLimit(globalLimit);

    // QVector<double> prices = {81, 93, 98, 89, 88}; // Example data
    // int period = prices.size(); // Look-back period for the regression
    // calculateLinearRegression(prices, period);
    // return 0;

    // auto result = app.exec();
    auto result = a.exec();
    TA_Shutdown();
    return result;
}
