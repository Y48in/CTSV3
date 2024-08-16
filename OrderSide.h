#ifndef ORDERSIDE_H
#define ORDERSIDE_H

#include <QObject>
#include <QMetaType>

class OrderSide : public QObject
{
    Q_OBJECT
public:
    enum OrderSideEnum {
        Buy,
        Sell
    };
    Q_ENUM(OrderSideEnum)
};
Q_DECLARE_METATYPE(OrderSide::OrderSideEnum)

#endif // ORDERSIDE_H
