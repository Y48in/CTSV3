#ifndef PROFITPLAN_H
#define PROFITPLAN_H

#include <QObject>
#include <QList>
#include <QDateTime>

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

    void invest(double investableBalanceRateToUse);
    void pullOut(double availableAssetBalanceRateToSell);

    bool investOpportunityOpen() const;
    void setInvestOpportunityOpen(bool newInvestOpportunityOpen);

    double currentTotalInvestmentRate() const;

    double currentPriceBeforeCommands() const;
    void setCurrentPriceBeforeCommands(double currentPrice);

    QDateTime currentTimeBeforeCommands() const;
    void setCurrentTimeBeforeCommands(const QDateTime &newCurrentTimeBeforeCommands);

signals:
    void investOpportunityOpenChanged(bool newInvestOpportunityOpen);
    void profitabilityIndexChanged(ReliableDouble oldProfitabilityIndex, ReliableDouble newProfitabilityIndex);
    void planFinished();
    void investSignal(double investableBalanceRateToUse); // 0.0-1.0 range. 1 buys base asset as much as investable balance allows
    void pullOutSignal(double availableAssetBalanceRateToSell); // 0.0-1.0 range. 1 sells all available balance

private:
    MarketStatus::MarketStatusEnum m_marketStatus;
    bool m_investOpportunityOpen {false};
    ReliableDouble m_profitabilityIndex;
    double m_currentTotalInvestmentRate {0.0};
    // used for profiling purposes
    double m_currentPriceBeforeCommands;
    QDateTime m_currentTimeBeforeCommands;
};

#endif // PROFITPLAN_H
