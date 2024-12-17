#include "bingxordermanager.h"
#include <QTimer>

BingXOrderManager::BingXOrderManager(QObject *parent)
    : OrderManagerBase{parent}
{
}

// void BingXOrderManager::setBroker(QSharedPointer<IBroker> broker)
// {
//     auto bingXSptr = broker.dynamicCast<BingX>();
//     if(!bingXSptr)
//         return;
//     m_broker = bingXSptr;
// }

void BingXOrderManager::placeMarketBuyOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, const BrokerAccountCredentials &credentials, const TradingPair &pair, double quoteQuantity)
{
    // TODO: this is a hotfix. remove it and check in spotmarketmanager instead
    if(pair.quoteCurrency == CurrencyName::USDT && quoteQuantity < 1.00)
        return;
    if(!m_broker->isTradeable(pair))
        return;
    double pairPriceStep = m_broker->pairPriceStep(pair);
    quoteQuantity = std::floor(quoteQuantity/pairPriceStep)*pairPriceStep;
    if(quoteQuantity == 0)
        return;
    QSharedPointer<BingXSpotOrder> spotOrder {new BingXSpotOrder};
    spotOrder->pair = pair;
    spotOrder->side = OrderSide::Buy;
    spotOrder->type = BingXSpotOrderType::Market;
    spotOrder->quoteOrderQuantity = quoteQuantity;
    m_broker->placeSpotOrder(environment, credentials, spotOrder);
}

void BingXOrderManager::placeMarketSellOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, const BrokerAccountCredentials &credentials, const TradingPair &pair, double baseQuantity)
{
    if(!m_broker->isTradeable(pair))
        return;
    double pairBaseQuantityStep = m_broker->pairBaseQuantityStep(pair);
    baseQuantity = std::floor(baseQuantity/pairBaseQuantityStep)*pairBaseQuantityStep;
    if(baseQuantity == 0)
        return;
    QSharedPointer<BingXSpotOrder> spotOrder {new BingXSpotOrder};
    spotOrder->pair = pair;
    spotOrder->side = OrderSide::Sell;
    spotOrder->type = BingXSpotOrderType::Market;
    spotOrder->quantity = baseQuantity;
    m_broker->placeSpotOrder(environment, credentials, spotOrder);
}
