#ifndef BINGXSPOTORDERUPDATEREPORT_H
#define BINGXSPOTORDERUPDATEREPORT_H

#include <QtGlobal>
#include <QString>
#include <QDateTime>

#include "TradingPair.h"
#include "OrderSide.h"
#include "BingXSpotOrderType.h"
#include "BingXSpotOrderStatus.h"

struct BingXSpotOrderUpdateReport
{
    QString eventType; // e : executionReport
    TradingPair tradingPair; // s
    OrderSide::OrderSideEnum orderSide; // S
    BingXSpotOrderType::BingXSpotOrderTypeEnum orderType; // o
    double originalOrderBaseQuantity; // q
    double originalOrderBasePrice; // p
    QString transactionType; // x : NEW TRADE
    BingXSpotOrderStatus::BingXSpotOrderStatusEnum orderStatus; // X
    QString orderID; // i
    double lastTransactionBaseQuantity; // l
    double accumulatedBaseQuantity; // z
    double lastTransactionBasePrice; // L
    double feeQuantity; // n - amount of target currency reducted for fees
    Currency currencyUsedForFee; // N
    QDateTime transactionTime; // T
    QString transactionID; // t
    QDateTime orderCreationTime; // O
    double accumulatedTransactionQuoteQuantity; // Z
    double lastTransactionQuoteQuantity; // Y
    double originalQuoteQuantity; // Q
};

#endif // BINGXSPOTORDERUPDATEREPORT_H
