#ifndef PROFITPLAN_H
#define PROFITPLAN_H

#include <QObject>

#include "MarketStatus.h"
#include "ReliableDouble.h"

class ProfitPlan : public QObject
{
    Q_OBJECT
public:
    explicit ProfitPlan(QObject *parent = nullptr);

    MarketStatus::MarketStatusEnum marketStatus() const;
    void setMarketStatus(const MarketStatus::MarketStatusEnum &newMarketStatus);

    quint32 priority() const;
    void setPriority(quint32 newPriority);

    ReliableDouble profitabilityIndex() const;
    void setProfitabilityIndex(const ReliableDouble &newProfitabilityIndex);

    void finish();

signals:
    void priorityChanged(quint32 oldPriority, quint32 newPriority);
    void profitabilityIndexChanged(ReliableDouble oldProfitabilityIndex, ReliableDouble newProfitabilityIndex);
    void planFinished();
    void buyAsset(double investableBalanceRateToUse); // 0.0-1.0 range. 1 buys base asset as much as investable balance allows
    void sellAsset(double availableAssetBalanceRateToSell); // 0.0-1.0 range. 1 sells all available balance

private:
    MarketStatus::MarketStatusEnum m_marketStatus;
    quint32 m_priority {1};
    ReliableDouble m_profitabilityIndex;
};

#endif // PROFITPLAN_H
