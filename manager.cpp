#include "manager.h"
#include <QMetaEnum>
#include "strategyprofiler.h"
#include "wavestrategy.h"
#include "channelstrategy.h"
#include "supportresistlevelv2.h"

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

    auto genericDeleter = [=, this](auto *obj) {
        obj->deleteLater();
        auto tradeRawPtr = dynamic_cast<ITradeModule *>(obj);
        if(tradeRawPtr)
        {
            tradeSubscriptions[broker][environment][market][pair].remove(tradeRawPtr);
            if(!brokers.contains(broker))
                return;
            auto &brokerSptr = brokers[broker];
            if(tradeSubscriptions[broker][environment][market][pair].isEmpty())
                brokerSptr->unSubscribeTrades(environment, market, pair);
        }
        auto candleRawPtr = dynamic_cast<ICandleModule *>(obj);
        if(candleRawPtr)
        {
            auto requiredTimeframes = candleRawPtr->requiredCandleSubscriptionTimeframes();
            for(const auto &timeframe : std::as_const(requiredTimeframes))
            {
                candleSubscriptions[broker][environment][market][pair][timeframe].remove(candleRawPtr);
                if(!brokers.contains(broker))
                    return;
                auto &brokerSptr = brokers[broker];
                if(candleSubscriptions[broker][environment][market][pair][timeframe].isEmpty())
                    brokerSptr->unSubscribeCandles(environment, market, CandleID {pair, timeframe});
                if(candleSubscriptions[broker][environment][market][pair].isEmpty())
                    candleSubscriptions[broker][environment][market].remove(pair);
            }
        }
    };

    auto genericInstantiator = [&](auto *obj) {
        QWeakPointer<IBroker> targetBrokerWeakptr = brokers[broker];
        QObject::connect(obj, &StrategyModuleBase::initialized, this, [=, this]() {
            const auto &subscribedAccountCredentialsSet = plugResultSubscriptions[strategyType][broker][environment][market][pair];
            for(const auto &credential : subscribedAccountCredentialsSet)
            {
                if(!m_userAccounts.contains(credential))
                    continue;
                auto &targetUserAccountSptr = m_userAccounts[credential];
                auto &targetStrategyRouterRef = targetUserAccountSptr->strategyRouter();
                targetStrategyRouterRef.setStrategyInitializationStatus(strategyType, broker, environment, market, pair, true);
            }
        });
        auto tradeRawPtr = dynamic_cast<ITradeModule *>(obj);
        if(tradeRawPtr)
        {
            if(tradeSubscriptions[broker][environment][market][pair].isEmpty())
                brokerSptr->subscribeTrades(environment, market, pair);
            tradeSubscriptions[broker][environment][market][pair].insert(tradeRawPtr);
            // TODO: do this outside of this class or via some other mechanism
            enableTradeBasedPriceModule(broker, environment, market, pair);
        }
        auto candleRawPtr = dynamic_cast<ICandleModule *>(obj);
        if(candleRawPtr)
        {
            candleRawPtr->setCandleRequestCallback([=, this](Timeframe::TimeframeEnum timeframe, QDateTime startTime, QDateTime endTime){
                auto brokerSptr = targetBrokerWeakptr.lock();
                if(!brokerSptr)
                    return;
                brokerSptr->requestCandleData(obj, environment, market, CandleID {pair, timeframe}, startTime, endTime, brokerSptr->candleDataRequestBatchMax(environment, market));
            });
            candleRawPtr->setCandleDataRequestBatchMax(brokers[broker]->candleDataRequestBatchMax(environment, market));
            auto requiredTimeframes = candleRawPtr->requiredCandleSubscriptionTimeframes();
            for(const auto &timeframe : std::as_const(requiredTimeframes))
            {
                if(candleSubscriptions[broker][environment][market][pair][timeframe].isEmpty())
                    brokerSptr->subscribeCandles(environment, market, CandleID {pair, timeframe});
                candleSubscriptions[broker][environment][market][pair][timeframe].insert(candleRawPtr);
            }
        }
    };

    switch (strategyType) {
    case StrategyType::Wave:
    {
        WaveStrategy *waveStrategyRawPtr = new WaveStrategy;
        QSharedPointer<WaveStrategy> waveStrategySptr {waveStrategyRawPtr, genericDeleter};
        strategySptr = waveStrategySptr;
        genericInstantiator(waveStrategyRawPtr);
    }
    break;
    case StrategyType::Channel:
    {
        ChannelStrategy *channelStrategyRawPtr = new ChannelStrategy;
        QSharedPointer<ChannelStrategy> channelStrategySptr {channelStrategyRawPtr, genericDeleter};
        strategySptr = channelStrategySptr;
        genericInstantiator(channelStrategyRawPtr);
    }
    break;
    case StrategyType::SupportResistLevelV2:
    {
        SupportResistLevelV2 *pivotStrategyRawPtr = new SupportResistLevelV2;
        QSharedPointer<SupportResistLevelV2> pivotStrategySptr {pivotStrategyRawPtr, genericDeleter};
        strategySptr = pivotStrategySptr;
        genericInstantiator(pivotStrategyRawPtr);
    }
    break;
    default:
        return;
    }
    strategySptr->setBroker(brokers[broker]);
    strategySptr->setEnvironment(environment);
    strategySptr->setMarket(market);
    strategySptr->setPair(pair);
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
        // StrategyProfiler::instance()->onNewProfitPlan(strategyType, broker, environment, market, pair, profitPlan);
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
    auto eraseHash = [&](auto &hash) {
        hash[strategyType][broker][environment][market].remove(pair);
        if(hash[strategyType][broker][environment][market].isEmpty())
        {
            hash[strategyType][broker][environment].remove(market);
            if(hash[strategyType][broker][environment].isEmpty())
            {
                hash[strategyType][broker].remove(environment);
                if(hash[strategyType][broker].isEmpty())
                {
                    hash[strategyType].remove(broker);
                    if(hash[strategyType].isEmpty())
                    {
                        hash.remove(strategyType);
                    }
                }
            }
        }
    };
    // remove strategy from active strategies and also remove its plug
    eraseHash(activeStrategies);
    eraseHash(strategyPlugs);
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
    auto &strategyRouter = userAccount->strategyRouter();
    strategyRouter.setStrategySubscriptionStatus(strategyType, broker, environment, market, pair, true);
    if(activeStrategies.contains(strategyType)
        && activeStrategies[strategyType].contains(broker)
        && activeStrategies[strategyType][broker].contains(environment)
        && activeStrategies[strategyType][broker][environment].contains(market)
        && activeStrategies[strategyType][broker][environment][market].contains(pair))
    {
        const auto &targetStrategy = activeStrategies[strategyType][broker][environment][market][pair];
        strategyRouter.setStrategyInitializationStatus(strategyType, broker, environment, market, pair, targetStrategy->isInitialized());
    }
    else
    {
        strategyRouter.setStrategyInitializationStatus(strategyType, broker, environment, market, pair, false);
    }
}

void Manager::removeUserStrategySubscription(UserAccountCredentials credentials, StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(!m_userAccounts.contains(credentials))
        return;
    auto &userAccount = m_userAccounts[credentials];
    plugResultSubscriptions[strategyType][broker][environment][market][pair].remove(credentials);
    auto &strategyRouter = userAccount->strategyRouter();
    const auto &targetStrategy = activeStrategies[strategyType][broker][environment][market][pair];
    strategyRouter.setStrategySubscriptionStatus(strategyType, broker, environment, market, pair, false);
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
    auto connectBrokerSignals = [=, this](IBroker *broker) {
        const auto brokerType = broker->brokerType();
        QObject::connect(broker, &IBroker::newTrade, this, [=, this](BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<NewTradeReport> newTradeReport) {
            if(!tradeSubscriptions[brokerType][environment][market].contains(pair))
                return;
            const auto &subscribedTradeModules = tradeSubscriptions[brokerType][environment][market][pair];
            for(const auto &tradeModuleRawPtr : std::as_const(subscribedTradeModules))
            {
                tradeModuleRawPtr->onNewTrade(newTradeReport);
            }
        });
        QObject::connect(broker, &IBroker::newCandle, this, [=, this](BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, QSharedPointer<CandleData> newCandleDataReport) {
            if(!candleSubscriptions[brokerType][environment][market].contains(candleID.tradingPair) || !candleSubscriptions[brokerType][environment][market][candleID.tradingPair].contains(candleID.timeframe))
                return;
            const auto &subscribedCandleModules = candleSubscriptions[brokerType][environment][market][candleID.tradingPair][candleID.timeframe];
            for(const auto &candleModuleRawPtr : std::as_const(subscribedCandleModules))
            {
                candleModuleRawPtr->onNewCandle(candleID.timeframe, newCandleDataReport);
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
