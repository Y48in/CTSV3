#ifndef BINGXSPOTORDER_H
#define BINGXSPOTORDER_H

#include <QObject>

#include "TradingPair.h"
#include "OrderSide.h"
#include "BingXSpotOrderType.h"
#include "BingXTimeInForce.h"

class BingXSpotOrder : public QObject
{
    Q_OBJECT
public:
    explicit BingXSpotOrder(QObject *parent = nullptr);

    TradingPair pair;
    OrderSide::OrderSideEnum side;
    double price;
    BingXSpotOrderType::BingXSpotOrderTypeEnum type;
    double stopPrice {-1};
    double quantity {-1};
    double quoteOrderQuantity {-1};
    QString userOrderID;
    BingXTimeInForce::BingXTimeInForceEnum timeInForce {BingXTimeInForce::GTC};

signals:
};

#endif // BINGXSPOTORDER_H
