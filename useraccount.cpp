#include "useraccount.h"

UserAccount::UserAccount(QObject *parent)
    : QObject{parent}
{
    // connect strategy router output (routed evaluations) to market selector
    QObject::connect(&m_strategyRouter, &StrategyRouter::brokerMarketPairRoutedEvaluationSet, &m_marketSelector, &MarketSelector::onBrokerMarketPairEvaluationSet);
    // connect market selector output (filtered evaluations) to target BrokerAccount
    QObject::connect(&m_marketSelector, &MarketSelector::brokerMarketPairFilteredEvaluationSet, this, [&](BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation evaluation) {
        auto &recipientBrokerAccounts = brokerAccounts[broker][environment];
        for(auto i = recipientBrokerAccounts.cbegin(), end = recipientBrokerAccounts.cend(); i != end; ++i)
        {
            const auto &brokerAccountCredentials = i.key();
            const auto &brokerAccountBaseSptr = i.value();
            brokerAccountBaseSptr->onMarketPairEvaluationSet(market, pair, evaluation);
        }
    });
}

void UserAccount::setBrokersPtr(QHash<BrokerType::BrokerTypeEnum, QSharedPointer<IBroker> > *brokersSptr)
{
    m_brokers = brokersSptr;
}

void UserAccount::setPriceTrackersPtr(QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSharedPointer<PriceTracker> > > > *priceTrackersPtr)
{
    m_priceTrackers = priceTrackersPtr;
}

UserAccountCredentials UserAccount::credentials() const
{
    return m_credentials;
}

void UserAccount::setCredentials(const UserAccountCredentials &newCredentials)
{
    m_credentials = newCredentials;
}

StrategyRouter &UserAccount::strategyRouter()
{
    return m_strategyRouter;
}

MarketSelector &UserAccount::marketSelector()
{
    return m_marketSelector;
}

void UserAccount::addBrokerAccount(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials)
{
    if(brokerAccounts[broker][environment].contains(credentials))
        return;
    QSharedPointer<BrokerAccountManager> brokerAccount {new BrokerAccountManager};
    // switch (broker) {
    // case BrokerType::BingX:
    // {
    //     brokerAccount.reset();
    // }
    // break;
    // default:
    //     return;
    // }
    brokerAccount->setPriceTrackers((*m_priceTrackers)[broker][environment]);
    brokerAccount->setCredentials(credentials);
    brokerAccount->setBrokerType(broker);
    brokerAccount->setEnvironment(environment);
    if(!m_brokers->contains(broker))
        return;
    auto brokerSptr = (*m_brokers)[broker];
    brokerAccount->setBrokerObject(brokerSptr);
    brokerAccounts[broker][environment].insert(credentials, brokerAccount);
    brokerSptr->fetchAllBalances(environment, credentials, MarketType::Spot);
    brokerSptr->openPrivateStream(environment, credentials, MarketType::Spot);
}

QSharedPointer<BrokerAccountManager> UserAccount::brokerAccount(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials)
{
    if(!brokerAccounts[broker][environment].contains(credentials))
        return QSharedPointer<BrokerAccountManager>();
    return brokerAccounts[broker][environment][credentials];
}
