#include "useraccount.h"

UserAccount::UserAccount(QObject *parent)
    : QObject{parent}
{
    // connect strategy router output (routed evaluations) to market selector
    QObject::connect(m_strategyRouter.get(), &StrategyRouter::brokerMarketPairRoutedEvaluationSet, m_marketSelector.get(), &MarketSelector::onBrokerMarketPairEvaluationSet);
    // connect market selector output (filtered evaluations) to target BrokerAccount
    QObject::connect(m_marketSelector.get(), &MarketSelector::brokerMarketPairFilteredEvaluationSet, this, [&](BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation evaluation) {
        auto &recipientBrokerAccounts = brokerAccounts[broker][environment];
        QHashIterator<BrokerAccountCredentials, QSharedPointer<BrokerAccountBase> > i(recipientBrokerAccounts);
        while(i.hasNext())
        {
            i.next();
            const auto &brokerAccountCredentials = i.key();
            const auto &brokerAccountBaseSptr = i.value();
            brokerAccountBaseSptr->onMarketPairEvaluationSet(market, pair, evaluation);
        }
    });
}

void UserAccount::setBrokersSptr(QSharedPointer<QHash<BrokerType::BrokerTypeEnum, QSharedPointer<IBroker> > > brokersSptr)
{
    m_brokers = brokersSptr;
}

UserAccountCredentials UserAccount::credentials() const
{
    return m_credentials;
}

void UserAccount::setCredentials(const UserAccountCredentials &newCredentials)
{
    m_credentials = newCredentials;
}

QSharedPointer<StrategyRouter> UserAccount::strategyRouter()
{
    return m_strategyRouter;
}

QSharedPointer<MarketSelector> UserAccount::marketSelector()
{
    return m_marketSelector;
}

void UserAccount::addBrokerAccount(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials)
{
    if(brokerAccounts[broker][environment].contains(credentials))
        return;
    QSharedPointer<BrokerAccountBase> brokerAccount {new BrokerAccountBase};
    // switch (broker) {
    // case BrokerType::BingX:
    // {
    //     brokerAccount.reset();
    // }
    // break;
    // default:
    //     return;
    // }
    brokerAccount->setCredentials(credentials);
    brokerAccount->setBrokerType(broker);
    brokerAccount->setEnvironment(environment);
    auto brokersSptr = m_brokers.lock();
    if(!brokersSptr)
        return;
    if(!brokersSptr->contains(broker))
        return;
    auto brokerSptr = (*brokersSptr)[broker];
    brokerAccount->setBrokerObject(brokerSptr);
    brokerAccounts[broker][environment].insert(credentials, brokerAccount);
}

QSharedPointer<BrokerAccountBase> UserAccount::brokerAccount(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials)
{
    if(!brokerAccounts[broker][environment].contains(credentials))
        return QSharedPointer<BrokerAccountBase>();
    return brokerAccounts[broker][environment][credentials];
}
