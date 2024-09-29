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

    ReliableDouble profitabilityIndex() const;
    void setProfitabilityIndex(const ReliableDouble &newProfitabilityIndex);

    void finish();

    void buyAsset(double investableBalanceRateToUse);
    void sellAsset(double availableAssetBalanceRateToSell);

    bool investOpportunityOpen() const;
    void setInvestOpportunityOpen(bool newInvestOpportunityOpen);

signals:
    void investOpportunityOpenChanged(bool newInvestOpportunityOpen);
    void profitabilityIndexChanged(ReliableDouble oldProfitabilityIndex, ReliableDouble newProfitabilityIndex);
    void planFinished();
    void buyAssetSignal(double investableBalanceRateToUse); // 0.0-1.0 range. 1 buys base asset as much as investable balance allows
    void sellAssetSignal(double availableAssetBalanceRateToSell); // 0.0-1.0 range. 1 sells all available balance

private:
    MarketStatus::MarketStatusEnum m_marketStatus;
    bool m_investOpportunityOpen {false};
    ReliableDouble m_profitabilityIndex;
};

#endif // PROFITPLAN_H
