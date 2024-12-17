#ifndef COINEXSPOTORDERTYPE_H
#define COINEXSPOTORDERTYPE_H

#include <QObject>

class CoinExSpotOrderType : public QObject
{
    Q_OBJECT
public:
    enum CoinExSpotOrderTypeEnum
    {
        Limit,
        Market,
        Maker_Only,
        IOC,
        FOK
    };
    Q_ENUM(CoinExSpotOrderTypeEnum)
};

#endif // COINEXSPOTORDERTYPE_H
