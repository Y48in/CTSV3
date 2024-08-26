#ifndef STRATEGYPLUG_H
#define STRATEGYPLUG_H

#include <QObject>
#include <QMap>

#include "MarketEvaluation.h"
#include "TradingPair.h"

// class used to hold raw history of each strategy's output
class StrategyPlug : public QObject
{
    Q_OBJECT
public:
    explicit StrategyPlug(QObject *parent = nullptr);
    const QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, MarketEvaluation> > >& sortedEvaluations() const;

signals:
    void newPairEvaluation(TradingPair pair, MarketEvaluation newEvaluation);
    void pairEvaluationUpdated(TradingPair pair, MarketEvaluation oldEvaluation, MarketEvaluation newEvaluation);

public slots:
    void evaluationUpdated(TradingPair pair, MarketEvaluation newEvaluation);

private:
    QHash<TradingPair, MarketEvaluation> evaluationsPerPair;
    QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, MarketEvaluation> >> m_sortedEvaluations;
};

#endif // STRATEGYPLUG_H
