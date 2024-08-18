#ifndef ITRADEMODULE_H
#define ITRADEMODULE_H

#include <QObject>

#include "NewTradeReport.h"

class ITradeModule : public QObject
{
    Q_OBJECT
public:
    explicit ITradeModule(QObject *parent) : QObject{parent} {}
    virtual ~ITradeModule(){}

public slots:
    virtual void onNewTrade(QSharedPointer<NewTradeReport> newTrade) = 0;
};
Q_DECLARE_INTERFACE(ITradeModule, "ITradeModule")

#endif // ITRADEMODULE_H
