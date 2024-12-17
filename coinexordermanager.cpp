#include "coinexordermanager.h"

CoinExOrderManager::CoinExOrderManager(QObject *parent)
    : OrderManagerBase{parent}
{}

void CoinExOrderManager::placeMarketBuyOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, const BrokerAccountCredentials &credentials, const TradingPair &pair, double quoteQuantity)
{
    // TODO: this is a hotfix. remove it and check in spotmarketmanager instead
    if(pair.quoteCurrency == CurrencyName::USDT && quoteQuantity < 1.00)
        return;
    if(quoteQuantity == 0)
        return;
    QSharedPointer<CoinExSpotOrder> spotOrder {new CoinExSpotOrder};
    spotOrder->pair = pair;
    spotOrder->side = OrderSide::Buy;
    spotOrder->type = CoinExSpotOrderType::Market;
    spotOrder->quantity = quoteQuantity;
    m_broker->placeSpotOrder(environment, credentials, spotOrder);
}

void CoinExOrderManager::placeMarketSellOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, const BrokerAccountCredentials &credentials, const TradingPair &pair, double baseQuantity)
{
    QSharedPointer<CoinExSpotOrder> spotOrder {new CoinExSpotOrder};
    spotOrder->pair = pair;
    spotOrder->side = OrderSide::Sell;
    spotOrder->type = CoinExSpotOrderType::Market;
    spotOrder->quantity = baseQuantity;
    m_broker->placeSpotOrder(environment, credentials, spotOrder);
}
