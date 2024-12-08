#ifndef BROKERTYPE_H
#define BROKERTYPE_H

#include <QObject>
#include <QQmlEngine>
#include <QMetaEnum>

class BrokerType : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_ELEMENT
public:
    BrokerType(QObject *parent=nullptr){}
    enum BrokerTypeEnum
    {
        BingX,
        CoinEx
    };
    Q_ENUM(BrokerTypeEnum)

    Q_INVOKABLE QVariantList getComboBoxModel() const
    {
        static auto metaEnum = QMetaEnum::fromType<BrokerTypeEnum>();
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
