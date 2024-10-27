#ifndef BROKERTYPE_H
#define BROKERTYPE_H

#include <QObject>
#include <QMetaEnum>

class BrokerType : public QObject
{
    Q_OBJECT
public:
    BrokerType(QObject *parent=nullptr){}
    enum BrokerTypeEnum
    {
        BingX
    };
    Q_ENUM(BrokerTypeEnum)

    static QByteArray getStringRepresentation(BrokerTypeEnum brokerTypeEnum)
    {
        static QMetaEnum metaEnum = QMetaEnum::fromType<BrokerTypeEnum>();
        auto result = metaEnum.valueToKey(brokerTypeEnum);
        if(result == nullptr)
            return QByteArray();
        return result;
    }
};
// Q_DECLARE_METATYPE(BrokerType::BrokerTypeEnum)

#endif // BROKERTYPE_H
