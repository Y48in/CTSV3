#ifndef USERACCOUNT_H
#define USERACCOUNT_H

#include <QObject>

#include "UserAccountCredentials.h"
#include "strategyrouter.h"

class UserAccount : public QObject
{
    Q_OBJECT
public:
    explicit UserAccount(QObject *parent = nullptr);

    UserAccountCredentials credentials() const;
    void setCredentials(const UserAccountCredentials &newCredentials);

    StrategyRouter &strategyRouter();

signals:

private:
    UserAccountCredentials m_credentials;
    StrategyRouter m_strategyRouter;
};

#endif // USERACCOUNT_H
