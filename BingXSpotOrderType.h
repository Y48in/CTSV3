#ifndef BINGXSPOTORDERTYPE_H
#define BINGXSPOTORDERTYPE_H

#include <QObject>

class BingXSpotOrderType : public QObject
{
    Q_OBJECT
public:
    BingXSpotOrderType(QObject *parent=nullptr){}
    enum BingXSpotOrderTypeEnum
    {
        Market,
        Limit,
        Take_Stop_Limit,
        Take_Stop_Market,
        Trigger_Limit,
        Trigger_Market
    };
    Q_ENUM(BingXSpotOrderTypeEnum)
};
// Q_DECLARE_METATYPE(BingXSpotOrderType::BingXSpotOrderTypeEnum)

#endif // BINGXSPOTORDERTYPE_H
