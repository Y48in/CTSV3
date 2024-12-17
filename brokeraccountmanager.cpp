#include "brokeraccountmanager.h"
#include "bingxordermanager.h"
#include "coinexordermanager.h"

BrokerAccountManager::BrokerAccountManager(QObject *parent)
    : QObject{parent}
{
    QObject::connect(&m_spotMarketManager, &SpotMarketManager::createMarketBuyOrder, this, [&](TradingPair pair, double quoteQuantity) {
        orderManager->placeMarketBuyOrder(m_environment, m_credentials, pair, quoteQuantity);
    });
    QObject::connect(&m_spotMarketManager, &SpotMarketManager::createMarketSellOrder, this, [&](TradingPair pair, double baseQuantity) {
        orderManager->placeMarketSellOrder(m_environment, m_credentials, pair, baseQuantity);
    });
}

BrokerAccountCredentials BrokerAccountManager::credentials() const
{
    return m_credentials;
}

void BrokerAccountManager::setCredentials(const BrokerAccountCredentials &newCredentials)
{
    m_credentials = newCredentials;
}

BrokerType::BrokerTypeEnum BrokerAccountManager::brokerType() const
{
    return m_brokerType;
}

void BrokerAccountManager::setBrokerType(const BrokerType::BrokerTypeEnum &newBrokerType)
{
    m_brokerType = newBrokerType;
    switch (m_brokerType) {
    case BrokerType::BingX:
    {
        orderManager.reset(new BingXOrderManager);
    }
    break;
    case BrokerType::CoinEx:
    {
        orderManager.reset(new CoinExOrderManager);
    }
    break;
    default:
        break;
    }
    // if(broker)
    //     orderManager->setBroker(broker);
}

BrokerEnvironment::BrokerEnvironmentEnum BrokerAccountManager::environment() const
{
    return m_environment;
}

void BrokerAccountManager::setEnvironment(const BrokerEnvironment::BrokerEnvironmentEnum &newEnvironment)
{
    m_environment = newEnvironment;
}

void BrokerAccountManager::setBrokerObject(QSharedPointer<IBroker> brokerSptr)
{
    broker = brokerSptr;
    // // not needed. placed for easier debug if we change code (you will know better what the problem is if something doesn't work, rather than the program crashing)
    // if(orderManager)
    //     orderManager->setBroker(brokerSptr);
}

void BrokerAccountManager::setPriceTrackers(QHash<MarketType::MarketTypeEnum, QSharedPointer<PriceTracker> > priceTrackers)
{
    m_priceTrackers = priceTrackers;
    m_spotBalanceManager.setPriceTracker(m_priceTrackers[MarketType::Spot]);
    m_spotMarketManager.setPriceTracker(m_priceTrackers[MarketType::Spot]);
}

SpotMarketManager *BrokerAccountManager::spotMarketManager()
{
    return &m_spotMarketManager;
}

SpotBalanceManager *BrokerAccountManager::spotBalanceManager()
{
    return &m_spotBalanceManager;
}

void BrokerAccountManager::onMarketPairProfitPlanSet(StrategyType::StrategyTypeEnum strategyType, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan)
{
    if(pair.baseCurrency == pair.quoteCurrency)
        return;
    // for investment limits, put limits in place based on number of steps existing inside current profitability index. this is also
    // input: all market pair evaluations, sorted
    // expected output: continuously, use any available balance to place orders on the most profitable market pairs, starting from the currently most profitable one, until you run out of balance

    // pull out from bad pairs and invest in better pairs if the difference % of profitabilityIndex is more than a threshold (switcher module). AUTO SET THIS THRESHOLD WHEN SELECTING STRATEGY IN ROUTER CLASS
    // switcher module must start from both ends of sorted evaluations and switch them until it hits a limit (balance investment limit for the most profitable market pair for example) or the difference falls below the threshold

    // have a balance manager to track available balance for each market and be able to get current investment limit for a market pair, and available balance in a market, and current investable balance for a market pair (combination of the last two)

    // store new evaluations inside this class aswell (inside switcher, or better call it market evaluator with switching functionality)

    // connect output of market evaluator to order manager so that it starts placing orders according to its provided balance. use simple order types for now, and use only spot market orders

    // upon market status switch, or market evaluator switch command, pull out or invest by giving ordermanager simple commands
    // (pull out completely means sell all base currencies and convert to reference quote currency)
    // (new orders are placed via free assets, so no worries. just ordermanager should command all orders at once and orders should track last command and execute it over time)

    // for now, invest in spot and market separately. later on we should manage all market wallets at once and move money around them based on some conditions and constraints
    // TODO: (brokeraccount-based router instead of useraccount-based router): when a strategy arrives, route it to spot/margin/futures based on user config. meaning each strategy-pair comp must have its own destination rules that are set in this class. by default each subscribed strategy should be routed to all markets
    switch (market) {
    case MarketType::Spot:
        m_spotMarketManager.onMarketPairProfitPlanSet(strategyType, pair, profitPlan);
        break;
    default:
        break;
    }
}

void BrokerAccountManager::onStrategySubscriptionStatusChanged(StrategyType::StrategyTypeEnum strategyType, MarketType::MarketTypeEnum market, TradingPair pair, bool subscribed)
{
    switch (market) {
    case MarketType::Spot:
        m_spotMarketManager.onStrategySubscriptionStatusChanged(strategyType, pair, subscribed);
        break;
    default:
        break;
    }
}

void BrokerAccountManager::onStrategyInitializationStatusChanged(StrategyType::StrategyTypeEnum strategyType, MarketType::MarketTypeEnum market, TradingPair pair, bool strategyInitialized)
{
    switch (market) {
    case MarketType::Spot:
        m_spotMarketManager.onStrategyInitializationStatusChanged(strategyType, pair, strategyInitialized);
        break;
    default:
        break;
    }
}

void BrokerAccountManager::onSpotBalanceChanged(Currency currency, SpotCurrencyBalanceStatus newBalance)
{
    m_spotBalanceManager.onBalanceChanged(currency, newBalance);
}

void BrokerAccountManager::onSpotBalancesFetched(QHash<Currency, SpotCurrencyBalanceStatus> balances)
{
    m_spotBalanceManager.onBalancesFetched(balances);
}
