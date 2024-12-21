#ifndef ORDERSIDE_H
#define ORDERSIDE_H

#include <QObject>
#include <QMetaEnum>

class OrderSide : public QObject
{
    Q_OBJECT
public:
    enum OrderSideEnum {
        Buy,
        Sell
    };
    Q_ENUM(OrderSideEnum)

    static QByteArray getStringRepresentation(OrderSideEnum environmentTypeEnum)
    {
        static QMetaEnum metaEnum = QMetaEnum::fromType<OrderSideEnum>();
        auto result = metaEnum.valueToKey(environmentTypeEnum);
        if(result == nullptr)
            return QByteArray();
        return result;
    }
};
// Q_DECLARE_METATYPE(OrderSide::OrderSideEnum)

#endif // ORDERSIDE_H
