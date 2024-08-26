#include "useraccount.h"

UserAccount::UserAccount(QObject *parent)
    : QObject{parent}
{}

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
