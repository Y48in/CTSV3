#ifndef BINGXSPOTORDERSTATUS_H
#define BINGXSPOTORDERSTATUS_H

#include <QObject>

class BingXSpotOrderStatus : public QObject
{
    Q_OBJECT
public:
    BingXSpotOrderStatus(QObject *parent=nullptr){}
    enum BingXSpotOrderStatusEnum
    {
        NEW,
        PENDING,
        PARTIALLY_FILLED,
        FILLED,
        CANCELED,
        FAILED
    };
    Q_ENUM(BingXSpotOrderStatusEnum)
};
// Q_DECLARE_METATYPE(BingXSpotOrderStatus::BingXSpotOrderStatusEnum)

#endif // BINGXSPOTORDERSTATUS_H
