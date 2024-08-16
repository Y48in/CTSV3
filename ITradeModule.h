#ifndef ITRADEMODULE_H
#define ITRADEMODULE_H

#include <QObject>

#include "TradeReport.h"

class ITradeModule : public QObject
{
    Q_OBJECT
public:
    explicit ITradeModule(QObject *parent) : QObject{parent} {}
    virtual ~ITradeModule(){}

public slots:
    virtual void onNewTrade(QSharedPointer<TradeReport> newTrade) = 0;
};
Q_DECLARE_INTERFACE(ITradeModule, "ITradeModule")

#endif // ITRADEMODULE_H
