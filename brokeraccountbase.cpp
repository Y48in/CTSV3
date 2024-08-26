#include "brokeraccountbase.h"

BrokerAccountBase::BrokerAccountBase()
{}

BrokerAccountCredentials BrokerAccountBase::credentials() const
{
    return m_credentials;
}

void BrokerAccountBase::setCredentials(const BrokerAccountCredentials &newCredentials)
{
    m_credentials = newCredentials;
}

BrokerType::BrokerTypeEnum BrokerAccountBase::brokerType() const
{
    return m_brokerType;
}

void BrokerAccountBase::setBrokerType(const BrokerType::BrokerTypeEnum &newBrokerType)
{
    m_brokerType = newBrokerType;
}

BrokerEnvironment::BrokerEnvironmentEnum BrokerAccountBase::environment() const
{
    return m_environment;
}

void BrokerAccountBase::setEnvironment(const BrokerEnvironment::BrokerEnvironmentEnum &newEnvironment)
{
    m_environment = newEnvironment;
}
