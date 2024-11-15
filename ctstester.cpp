#include "ctstester.h"

CTSTester::CTSTester(QObject *parent)
    : QObject{parent}
{
    spotBalanceManager.setPriceTracker(priceTracker);
    spotMarketManager.setPriceTracker(priceTracker);
}

void CTSTester::testSpotMarketManagerMultiPairSamePriorityAllInAllOut()
{
    qDebug() << "-------------------TEST START-------------------";
    spotBalanceManager.setUseGlobalLimit(true);
    QHash<BalanceLimitType::BalanceLimitTypeEnum, double> globalLimit;
    globalLimit.insert(BalanceLimitType::FractionOfTotalAssets, 0.1);
    spotBalanceManager.setGlobalLimit(globalLimit);
    QList<QMetaObject::Connection> disconnectList;
    disconnectList.append(QObject::connect(&spotMarketManager, &SpotMarketManager::createMarketBuyOrder, this, [=, this](TradingPair pair, double quoteQuantity) {
        qDebug() << QStringLiteral("Buy %1 quoteQuantity %2").arg(pair.toString()).arg(quoteQuantity);
    }));
    disconnectList.append(QObject::connect(&spotMarketManager, &SpotMarketManager::createMarketSellOrder, this, [=, this](TradingPair pair, double baseQuantity) {
        qDebug() << QStringLiteral("Sell %1 baseQuantity %2").arg(pair.toString()).arg(baseQuantity);
    }));
    Currency refCurrency {CurrencyName::USDT};
    Currency btc {"BTC"};
    Currency eth {"ETH"};
    Currency sol {"SOL"};
    TradingPair btcPair {btc, refCurrency};
    TradingPair ethPair {eth, refCurrency};
    TradingPair solPair {sol, refCurrency};
    QSharedPointer<ProfitPlan> btcProfitPlan {new ProfitPlan};
    btcProfitPlan->setProfitabilityIndex(0.0008);
    btcProfitPlan->setMarketStatus(MarketStatus::Rising);
    btcProfitPlan->setInvestOpportunityOpen(false);
    QSharedPointer<ProfitPlan> ethProfitPlan {new ProfitPlan};
    ethProfitPlan->setProfitabilityIndex(0.00005);
    ethProfitPlan->setMarketStatus(MarketStatus::Rising);
    ethProfitPlan->setInvestOpportunityOpen(false);
    qDebug() << "applying subscriptions to spotmarketmanager...";
    spotMarketManager.onStrategySubscriptionStatusChanged(StrategyType::Channel, btcPair, true);
    spotMarketManager.onStrategySubscriptionStatusChanged(StrategyType::Channel, ethPair, true);
    spotMarketManager.onStrategySubscriptionStatusChanged(StrategyType::Channel, solPair, true);
    qDebug() << "applying subscriptions to spotmarketmanager done";
    qDebug() << "setting balances...";
    spotBalanceManager.onBalanceChanged(refCurrency, {1000, 0});
    spotBalanceManager.onBalanceChanged(btc, {1, 0});
    spotBalanceManager.onBalanceChanged(eth, {10, 0});
    spotBalanceManager.onBalanceChanged(sol, {10, 0});
    qDebug() << "setting balances done";
    qDebug() << "setting prices...";
    priceTracker->setNewPrice(TradingPair {btc, refCurrency}, 70000);
    priceTracker->setNewPrice(TradingPair {eth, refCurrency}, 2500);
    priceTracker->setNewPrice(TradingPair {sol, refCurrency}, 1000);
    qDebug() << "setting prices done";
    qDebug() << "feeding profitplans to spotmarketmanager...";
    spotMarketManager.onMarketPairProfitPlanSet(StrategyType::Channel, btcPair, btcProfitPlan);
    spotMarketManager.onMarketPairProfitPlanSet(StrategyType::Channel, ethPair, ethProfitPlan);
    qDebug() << "feeding profitplans to spotmarketmanager done";
    qDebug() << "Emitting invest command for profitplans...";
    btcProfitPlan->invest(1);
    ethProfitPlan->invest(1);
    qDebug() << "Emitting invest command for profitplans done";
    qDebug() << "Emitting pullout command for eth...";
    ethProfitPlan->pullOut(1);
    qDebug() << "Emitting pullout command for eth done";
    qDebug() << "applying initializations to spotmarketmanager...";
    spotMarketManager.onStrategyInitializationStatusChanged(StrategyType::Channel, btcPair, true);
    spotMarketManager.onStrategyInitializationStatusChanged(StrategyType::Channel, ethPair, true);
    spotMarketManager.onStrategyInitializationStatusChanged(StrategyType::Channel, solPair, true);
    qDebug() << "applying initializations to spotmarketmanager done";
    qDebug() << "introducing sol profitplan...";
    QSharedPointer<ProfitPlan> solProfitPlan {new ProfitPlan};
    solProfitPlan->setProfitabilityIndex(0.001);
    solProfitPlan->setMarketStatus(MarketStatus::Rising);
    solProfitPlan->setInvestOpportunityOpen(false);
    spotMarketManager.onMarketPairProfitPlanSet(StrategyType::Channel, solPair, solProfitPlan);
    qDebug() << "introducing sol profitplan done";
    qDebug() << "emitting invest command for sol...";
    solProfitPlan->invest(1);
    qDebug() << "emitting invest command for sol done";
    qDebug() << "Emitting pullout for btc pair...";
    btcProfitPlan->pullOut(1);
    qDebug() << "Emitting pullout for btc pair done";
    qDebug() << "Emitting finish for btc pair...";
    btcProfitPlan->finish();
    qDebug() << "Emitting finish for btc pair done";
    qDebug() << "Emitting pullout for eth and sol pairs...";
    ethProfitPlan->pullOut(1);
    solProfitPlan->pullOut(1);
    qDebug() << "Emitting pullout for eth and sol pairs done";
    qDebug() << "Emitting finish for eth and sol pairs...";
    ethProfitPlan->finish();
    solProfitPlan->finish();
    qDebug() << "Emitting finish for eth and sol pairs done";
    qDebug() << "-------------------TEST END-------------------";
    for(const auto &connection : disconnectList)
        QObject::disconnect(connection);
}
