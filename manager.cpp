#include "manager.h"
#include "wavestrategy.h"
#include <QMetaEnum>

Manager::Manager(QObject *parent)
    : QObject{parent}
{
    initializeBrokers();
    initializePriceTrackers();
}

QHash<UserAccountCredentials, QSharedPointer<UserAccount> > &Manager::userAccounts()
{
    return m_userAccounts;
}

QSharedPointer<UserAccount> Manager::userAccount(UserAccountCredentials credentials)
{
    if(!m_userAccounts.contains(credentials))
        return QSharedPointer<UserAccount>();
    return m_userAccounts[credentials];
}

void Manager::enableStrategy(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(!brokers.contains(broker))
        return;
    auto &brokerSptr = brokers[broker];
    if(activeStrategies.contains(strategyType)
        && activeStrategies[strategyType].contains(broker)
        && activeStrategies[strategyType][broker].contains(environment)
        && activeStrategies[strategyType][broker][environment].contains(market)
        && activeStrategies[strategyType][broker][environment][market].contains(pair))
        return;
    QSharedPointer<StrategyModuleBase> strategySptr;

    switch (strategyType) {
    case StrategyType::Wave:
    {
        WaveStrategy *waveStrategyRawPtr = new WaveStrategy;
        QSharedPointer<WaveStrategy> waveStrategySptr {waveStrategyRawPtr, [=, this](WaveStrategy *obj) {
                                                          obj->deleteLater();
                                                          tradeSubscriptions[broker][environment][market][pair].remove(obj);
                                                          if(!brokers.contains(broker))
                                                              return;
                                                          auto &brokerSptr = brokers[broker];
                                                          if(tradeSubscriptions[broker][environment][market][pair].isEmpty())
                                                              brokerSptr->unSubscribeTrades(environment, market, pair);
                                                      }};
        strategySptr = waveStrategySptr;
        if(tradeSubscriptions[broker][environment][market][pair].isEmpty())
            brokerSptr->subscribeTrades(environment, market, pair);
        tradeSubscriptions[broker][environment][market][pair].insert(waveStrategySptr.get());
        // TODO: do this outside of this class or via some other mechanism
        enableTradeBasedPriceModule(broker, environment, market, pair);
    }
    break;
    default:
        return;
    }
    strategySptr->setBroker(brokers[broker]);
    activeStrategies[strategyType][broker][environment][market][pair] = strategySptr;
    // add the plug and its connections
    auto &strategyPlugSptr = strategyPlugs[strategyType][broker][environment][market][pair];
    strategyPlugSptr.reset(new StrategyPlug);
    QWeakPointer<StrategyPlug> strategyPlugWeakPtr {strategyPlugSptr};
    QObject::connect(strategySptr.get(), &StrategyModuleBase::newProfitPlan, this, [=, this](QSharedPointer<ProfitPlan> profitPlan) {
        auto strategyPlugSptr = strategyPlugWeakPtr.lock();
        if(!strategyPlugSptr)
            return;
        strategyPlugSptr->profitPlanSet(pair, profitPlan);
    });
    QObject::connect(strategyPlugSptr.get(), &StrategyPlug::pairProfitPlanSet, this, [=, this](TradingPair pair, QSharedPointer<ProfitPlan> profitPlan) {
        const auto &subscribedAccountCredentialsSet = plugResultSubscriptions[strategyType][broker][environment][market][pair];
        for(const auto &credential : subscribedAccountCredentialsSet)
        {
            if(!m_userAccounts.contains(credential))
                continue;
            auto &targetUserAccountSptr = m_userAccounts[credential];
            auto &targetStrategyRouterRef = targetUserAccountSptr->strategyRouter();
            targetStrategyRouterRef.onBrokerMarketPairStrategyProfitPlanSet(strategyType, broker, environment, market, pair, profitPlan);
        }
    });
}

void Manager::removeStrategy(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(!activeStrategies.contains(strategyType)
        || !activeStrategies[strategyType].contains(broker)
        || !activeStrategies[strategyType][broker].contains(environment)
        || !activeStrategies[strategyType][broker][environment].contains(market)
        || !activeStrategies[strategyType][broker][environment][market].contains(pair))
        return;
    // remove strategy from active strategies and also remove its plug
    activeStrategies[strategyType][broker][environment][market].remove(pair);
    if(activeStrategies[strategyType][broker][environment][market].isEmpty())
    {
        activeStrategies[strategyType][broker][environment].remove(market);
        if(activeStrategies[strategyType][broker][environment].isEmpty())
        {
            activeStrategies[strategyType][broker].remove(environment);
            if(activeStrategies[strategyType][broker].isEmpty())
            {
                activeStrategies[strategyType].remove(broker);
                if(activeStrategies[strategyType].isEmpty())
                {
                    activeStrategies.remove(strategyType);
                }
            }
        }
    }
    // do the same with plug
    strategyPlugs[strategyType][broker][environment][market].remove(pair);
    if(strategyPlugs[strategyType][broker][environment][market].isEmpty())
    {
        strategyPlugs[strategyType][broker][environment].remove(market);
        if(strategyPlugs[strategyType][broker][environment].isEmpty())
        {
            strategyPlugs[strategyType][broker].remove(environment);
            if(strategyPlugs[strategyType][broker].isEmpty())
            {
                strategyPlugs[strategyType].remove(broker);
                if(strategyPlugs[strategyType].isEmpty())
                {
                    strategyPlugs.remove(strategyType);
                }
            }
        }
    }
}

void Manager::addUserAccount(UserAccountCredentials credentials)
{
    if(m_userAccounts.contains(credentials))
        return;
    QSharedPointer<UserAccount> userAccount {new UserAccount};
    userAccount->setCredentials(credentials);
    userAccount->setBrokersPtr(&brokers);
    userAccount->setPriceTrackersPtr(&priceTrackers);
    m_userAccounts.insert(credentials, userAccount);
    QObject::connect(userAccount.get(), &UserAccount::brokerAccountAdded, this, [=, this](BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials brokerAccountCredentials) {
        brokerAccountToUserAccountHash[broker][environment].insert(brokerAccountCredentials, credentials);
    });
}

void Manager::addUserStrategySubscription(UserAccountCredentials credentials, StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(!m_userAccounts.contains(credentials))
        return;
    auto &userAccount = m_userAccounts[credentials];
    plugResultSubscriptions[strategyType][broker][environment][market][pair].insert(credentials);
}

void Manager::removeUserStrategySubscription(UserAccountCredentials credentials, StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(!m_userAccounts.contains(credentials))
        return;
    auto &userAccount = m_userAccounts[credentials];
    plugResultSubscriptions[strategyType][broker][environment][market][pair].remove(credentials);
}

void Manager::enableTradeBasedPriceModule(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(!brokers.contains(broker))
        return;
    if(tradeBasedPriceModules[broker][environment][market].contains(pair))
        return;
    auto &brokerSptr = brokers[broker];

    QSharedPointer<WeightedAveragePriceTracker> priceModule {new WeightedAveragePriceTracker, [=, this](WeightedAveragePriceTracker *obj) {
                                                                obj->deleteLater();
                                                                tradeSubscriptions[broker][environment][market][pair].remove(obj);
                                                                if(!brokers.contains(broker))
                                                                    return;
                                                                auto &brokerSptr = brokers[broker];
                                                                if(tradeSubscriptions[broker][environment][market][pair].isEmpty())
                                                                    brokerSptr->unSubscribeTrades(environment, market, pair);
                                                            }};
    tradeBasedPriceModules[broker][environment][market].insert(pair, priceModule);
    if(tradeSubscriptions[broker][environment][market][pair].isEmpty())
        brokerSptr->subscribeTrades(environment, market, pair);
    tradeSubscriptions[broker][environment][market][pair].insert(priceModule.get());
    QObject::connect(priceModule.get(), &WeightedAveragePriceTracker::newPrice, this, [=, this](QDateTime priceTime, double price) {
        priceTrackers[broker][environment][market]->setNewPrice(pair, price);
        const auto &priceModules = priceSubscriptions[broker][environment][market][pair];
        for(const auto &priceModule : std::as_const(priceModules))
        {
            priceModule->onNewPrice(priceTime, price);
        }
    });
}

void Manager::initializeBrokers()
{
    auto connectBrokerSignals = [&](IBroker *broker) {
        const auto brokerType = broker->brokerType();
        QObject::connect(broker, &IBroker::newTrade, this, [=, this](BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<NewTradeReport> newTradeReport) {
            const auto &subscribedTradeModules = tradeSubscriptions[brokerType][environment][market][pair];
            for(const auto &tradeModuleRawPtr : std::as_const(subscribedTradeModules))
            {
                tradeModuleRawPtr->onNewTrade(newTradeReport);
            }
        });
        QObject::connect(broker, &IBroker::spotBalanceChanged, this, [=, this](BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, Currency currency, SpotCurrencyBalanceStatus balance) {
            if(!brokerAccountToUserAccountHash[brokerType][environment].contains(credentials))
                return;
            const auto &userAccountCredentials = brokerAccountToUserAccountHash[brokerType][environment][credentials];
            auto &userAccount = m_userAccounts[userAccountCredentials];
            auto brokerAccount = userAccount->brokerAccount(brokerType, environment, credentials);
            // qDebug() << "spotBalanceChanged";
            // qDebug() << "brokerType: " << brokerType;
            // qDebug() << "environment: " << environment;
            // qDebug() << "credentials: " << credentials.toShortString();
            // qDebug() << "currency: " << currency.nameString;
            // qDebug() << "balance.free: " << balance.free;
            // qDebug() << "balance.blocked: " << balance.blocked;
            // return;
            brokerAccount->onSpotBalanceChanged(currency, balance);
        });
        QObject::connect(broker, &IBroker::spotBalancesFetched, this, [=, this](BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, QHash<Currency, SpotCurrencyBalanceStatus> balances) {
            if(!brokerAccountToUserAccountHash[brokerType][environment].contains(credentials))
                return;
            const auto &userAccountCredentials = brokerAccountToUserAccountHash[brokerType][environment][credentials];
            auto &userAccount = m_userAccounts[userAccountCredentials];
            auto brokerAccount = userAccount->brokerAccount(brokerType, environment, credentials);
            brokerAccount->onSpotBalancesFetched(balances);
        });
    };
    bingX.reset(new BingX);
    bingX->getPairInfos(BrokerEnvironment::MainNet, MarketType::Spot);
    brokers[BrokerType::BingX] = bingX;
    connectBrokerSignals(bingX.get());
}

void Manager::initializePriceTrackers()
{
    QMetaEnum brokersMetaEnum = QMetaEnum::fromType<BrokerType::BrokerTypeEnum>();
    for(int i {0}; i<brokersMetaEnum.keyCount(); ++i)
    {
        auto brokerType = static_cast<BrokerType::BrokerTypeEnum>(brokersMetaEnum.value(i));
        QMetaEnum environmentMetaEnum = QMetaEnum::fromType<BrokerEnvironment::BrokerEnvironmentEnum>();
        for(int j {0}; j<environmentMetaEnum.keyCount(); ++j)
        {
            auto environmentType = static_cast<BrokerEnvironment::BrokerEnvironmentEnum>(environmentMetaEnum.value(j));
            QMetaEnum marketMetaEnum = QMetaEnum::fromType<MarketType::MarketTypeEnum>();
            for(int k {0}; k<marketMetaEnum.keyCount(); ++k)
            {
                auto marketType = static_cast<MarketType::MarketTypeEnum>(marketMetaEnum.value(k));
                QSharedPointer<PriceTracker> priceTracker {new PriceTracker, [=, this](PriceTracker *obj) {
                                                              obj->deleteLater();
                                                          }};
                priceTrackers[brokerType][environmentType][marketType] = priceTracker;
            }
        }
    }
}
