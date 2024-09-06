#ifndef STRATEGYPLUG_H
#define STRATEGYPLUG_H

#include <QObject>
#include <QMap>
#include <QHash>
#include <QSharedPointer>

#include "weightedaveragepricetracker.h"
#include "MarketEvaluation.h"
#include "TradingPair.h"

// class used to hold raw history of each strategy's output
class StrategyPlug : public QObject
{
    Q_OBJECT
public:
    explicit StrategyPlug(QObject *parent = nullptr);
    // holds a strong pointer to the price module for this broker-environment-market-pair for the rest of the program to work with, as long as this is alive
    void setPriceModule(QSharedPointer<WeightedAveragePriceTracker> newPriceModuleSptr);
    inline const QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, MarketEvaluation> > > &sortedEvaluations() const;

signals:
    void pairEvaluationSet(TradingPair pair, MarketEvaluation evaluation);

public slots:
    void evaluationSet(TradingPair pair, MarketEvaluation evaluation);

private:
    QSharedPointer<WeightedAveragePriceTracker> priceModuleSptr;
    QHash<TradingPair, MarketEvaluation> evaluations;
    QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, MarketEvaluation> > > categorizedAndSortedEvaluations;
};

#endif // STRATEGYPLUG_H
