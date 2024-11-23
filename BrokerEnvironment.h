#ifndef BROKERENVIRONMENT_H
#define BROKERENVIRONMENT_H

#include <QObject>
#include <QQmlEngine>
#include <QMetaEnum>

class BrokerEnvironment : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_ELEMENT
public:
    BrokerEnvironment(QObject *parent=nullptr){}
    enum BrokerEnvironmentEnum
    {
        MainNet,
        TestNet
    };
    Q_ENUM(BrokerEnvironmentEnum)

    Q_INVOKABLE QVariantList getComboBoxModel() const
    {
        static auto metaEnum = QMetaEnum::fromType<BrokerEnvironmentEnum>();
        QVariantList result;
        for(int i{0}; i < metaEnum.keyCount(); ++i)
        {
            QVariantMap contents;
            contents["text"] = metaEnum.key(i);
            contents["value"] = metaEnum.value(i);
            result.append(contents);
        }
        return result;
    }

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
