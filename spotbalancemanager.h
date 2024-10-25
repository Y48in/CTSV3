#ifndef SPOTBALANCEMANAGER_H
#define SPOTBALANCEMANAGER_H

#include <QObject>
#include <QHash>

#include "Currency.h"
#include "Balance.h"
#include "BalanceLimitType.h"
#include "CurrencyBalanceStatus.h"
#include "TradingPair.h"
#include "pricetracker.h"

class SpotBalanceManager : public QObject
{
    Q_OBJECT
public:
    explicit SpotBalanceManager(QObject *parent = nullptr);
    void setPriceTracker(QSharedPointer<PriceTracker> priceTracker);
    // return value is the permitted quote currency amount to be invested in the base currency's market
    // this class should consider all Balance fields to calculate limit
    // pending fields are calculated for both ends as invested amount
    bool isInvestLimited(const Currency &baseCurrency);
    double investLimit(const Currency &basisQuoteCurrency, const Currency &baseCurrency);
    double investedQuantity(const Currency &currency);
    // Quantity that we can use to place orders with. means quantity of free currency subtracted by any pending block or pending consume amount
    double availableQuantity(const Currency &currency);

    void onNewPrice(const TradingPair &pair, double price);
    void onPriceAdded(const TradingPair &pair);

    void onBalanceChanged(Currency currency, SpotCurrencyBalanceStatus newBalance);
    void onBalancesFetched(QHash<Currency, SpotCurrencyBalanceStatus> balances);

    void setApplyLimit(Currency currency, BalanceLimitApplyType::BalanceLimitApplyTypeEnum newApplyLimit);
    void setLimit(Currency currency, QHash<BalanceLimitType::BalanceLimitTypeEnum, double> newLimits);
    void removeLimit(Currency currency);
    void setExemptFromGlobalLimit(Currency currency, bool newExemptFromGlobalLimit);
    void setExemptFromUnspecifiedAssetsLimit(Currency currency, bool newExemptFromUnspecifiedAssetsLimit);
    void setGlobalLimit(QHash<BalanceLimitType::BalanceLimitTypeEnum, double> newGlobalLimit);
    void clearGlobalLimit();
    void setUseGlobalLimit(bool newUseGlobalLimit);
    void setUnspecifiedAssetsLimit(QHash<BalanceLimitType::BalanceLimitTypeEnum, double> newUnspecifiedAssetsLimit);
    void clearUnspecifiedAssetsLimit();
    void setUseUnspecifiedAssetsLimit(bool newUseUnspecifiedAssetsLimit);

    double totalInitialInvestmentValue() const;
    void setTotalInitialInvestmentValue(double newTotalInitialInvestmentValue);

signals:
    void balanceAvailableChanged(Currency changedCurrency, double available);
    void balancesAvailableFetched(QSharedPointer<QHash<Currency, double> > newAvailableQuantities);

public slots:

private:
    QSharedPointer<PriceTracker> m_priceTracker;
    Currency m_referenceCurrency {CurrencyName::USDT};
    struct AssetDetails {
        Balance balance;
        BalanceLimitApplyType::BalanceLimitApplyTypeEnum limitApplyType {BalanceLimitApplyType::FollowUnspecifiedGlobalLimits};
        QHash<BalanceLimitType::BalanceLimitTypeEnum, double> limits;
        bool exemptFromGlobalLimit {false};
        bool exemptFromUnspecifiedAssetsLimit {false};
    };
    bool m_useGlobalLimit {true};
    QHash<BalanceLimitType::BalanceLimitTypeEnum, double> m_globalLimit;
    bool m_useUnspecifiedAssetsLimit {true};
    QHash<BalanceLimitType::BalanceLimitTypeEnum, double> m_unspecifiedAssetsLimit;
    // total value of all assets, represented in reference currency
    double m_totalAssetValue {0};
    double m_totalInitialInvestmentValue {0};
    QHash<Currency, AssetDetails> assets;
};

#endif // SPOTBALANCEMANAGER_H
