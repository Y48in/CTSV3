#ifndef COINEXSPOTORDER_H
#define COINEXSPOTORDER_H

#include <QObject>

#include "TradingPair.h"
#include "OrderSide.h"
#include "CoinExSpotOrderType.h"

class CoinExSpotOrder : public QObject
{
    Q_OBJECT
public:
    explicit CoinExSpotOrder(QObject *parent = nullptr);

    TradingPair pair;
    OrderSide::OrderSideEnum side;
    double price {-1};
    CoinExSpotOrderType::CoinExSpotOrderTypeEnum type;
    double quantity;
    QString userOrderID;

signals:
};

#endif // COINEXSPOTORDER_H
