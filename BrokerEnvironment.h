#ifndef BROKERENVIRONMENT_H
#define BROKERENVIRONMENT_H

#include <QObject>
#include <QMetaEnum>

class BrokerEnvironment : public QObject
{
    Q_OBJECT
public:
    BrokerEnvironment(QObject *parent=nullptr){}
    enum BrokerEnvironmentEnum
    {
        MainNet,
        TestNet
    };
    Q_ENUM(BrokerEnvironmentEnum)

    static QByteArray getStringRepresentation(BrokerEnvironmentEnum environmentTypeEnum)
    {
        static QMetaEnum metaEnum = QMetaEnum::fromType<BrokerEnvironmentEnum>();
        auto result = metaEnum.valueToKey(environmentTypeEnum);
        if(result == nullptr)
            return QByteArray();
        return result;
    }
};
// Q_DECLARE_METATYPE(BrokerEnvironment::BrokerEnvironmentEnum)

#endif // BROKERENVIRONMENT_H
