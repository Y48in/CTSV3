#include "manager.h"
#include "wavestrategy.h"

Manager::Manager(QObject *parent)
    : QObject{parent}
{
    initializeBrokers();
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
        QSharedPointer<WaveStrategy> waveStrategySptr {new WaveStrategy};
        strategySptr = waveStrategySptr;
        tradeSubscriptions[broker][environment][market][pair].insert(waveStrategySptr);
        brokerSptr->subscribeTrades(environment, market, pair);
    }
    break;
    default:
        return;
    }
    activeStrategies[strategyType][broker][environment][market][pair] = strategySptr;
    // add the plug and its connections
    auto &strategyPlugSptr = strategyPlugs[strategyType][broker][environment][market][pair];
    strategyPlugSptr.reset(new StrategyPlug);
    QWeakPointer<StrategyPlug> strategyPlugWeakPtr {strategyPlugSptr};
    QObject::connect(strategySptr.get(), &StrategyModuleBase::newEvaluation, this, [=, this](MarketEvaluation evaluation) {
        auto strategyPlugSptr = strategyPlugWeakPtr.lock();
        if(!strategyPlugSptr)
            return;
        strategyPlugSptr->evaluationUpdated(pair, evaluation);
    });
    QObject::connect(strategyPlugSptr.get(), &StrategyPlug::newPairEvaluation, this, [=, this](TradingPair pair, MarketEvaluation newEvaluation) {
        const auto &subscribedAccountCredentialsSet = plugResultSubscriptions[strategyType][broker][environment][market][pair];
        for(const auto &credential : subscribedAccountCredentialsSet)
        {
            if(!userAccounts.contains(credential))
                continue;
            auto &targetUserAccountSptr = userAccounts[credential];
            auto &targetStrategyRouterRef = targetUserAccountSptr->strategyRouter();
            targetStrategyRouterRef.onNewPairEvaluation(strategyType, broker, environment, market, pair, newEvaluation);
        }
    });
    QObject::connect(strategyPlugSptr.get(), &StrategyPlug::pairEvaluationUpdated, this, [=, this](TradingPair pair, MarketEvaluation oldEvaluation, MarketEvaluation newEvaluation) {
        const auto &subscribedAccountCredentialsSet = plugResultSubscriptions[strategyType][broker][environment][market][pair];
        for(const auto &credential : subscribedAccountCredentialsSet)
        {
            if(!userAccounts.contains(credential))
                continue;
            auto &targetUserAccountSptr = userAccounts[credential];
            auto &targetStrategyRouterRef = targetUserAccountSptr->strategyRouter();
            targetStrategyRouterRef.onPairEvaluationUpdated(strategyType, broker, environment, market, pair, oldEvaluation, newEvaluation);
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
    userAccounts[credentials].reset(new UserAccount);
}

void Manager::addUserStrategySubscription(UserAccountCredentials credentials, StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(!userAccounts.contains(credentials))
        return;
    auto &userAccount = userAccounts[credentials];
    plugResultSubscriptions[strategyType][broker][environment][market][pair].insert(credentials);
}

void Manager::removeUserStrategySubscription(UserAccountCredentials credentials, StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(!userAccounts.contains(credentials))
        return;
    auto &userAccount = userAccounts[credentials];
    plugResultSubscriptions[strategyType][broker][environment][market][pair].remove(credentials);
}

void Manager::initializeBrokers()
{
    auto connectBrokerSignals = [&](IBroker *broker) {
        const auto brokerType = broker->brokerType();
        QObject::connect(broker, &IBroker::newTrade, this, [=, this](BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<NewTradeReport> newTradeReport) {
            const auto &subscribedTradeModules = tradeSubscriptions[brokerType][environment][market][pair];
            for(const auto &tradeModuleWeakPtr : std::as_const(subscribedTradeModules))
            {
                auto tradeModuleSptr = tradeModuleWeakPtr.lock();
                if(!tradeModuleSptr)
                    continue;
                tradeModuleSptr->onNewTrade(newTradeReport);
            }
        });
    };
    bingX.reset(new BingX);
    brokers[BrokerType::BingX] = bingX;
    connectBrokerSignals(bingX.get());
}
