#ifndef MARKETTYPE_H
#define MARKETTYPE_H

#include <QObject>
#include <QQmlEngine>
#include <QMetaEnum>

class MarketType : public QObject
{
    Q_OBJECT
    QML_SINGLETON
    QML_ELEMENT
public:
    MarketType(QObject *parent=nullptr){}
    enum MarketTypeEnum
    {
        Spot,
        Margin,
        // Future,
    };
    Q_ENUM(MarketTypeEnum)

    Q_INVOKABLE QVariantList getComboBoxModel() const
    {
        static auto metaEnum = QMetaEnum::fromType<MarketTypeEnum>();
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

    static QByteArray getStringRepresentation(MarketTypeEnum marketTypeEnum)
    {
        static QMetaEnum metaEnum = QMetaEnum::fromType<MarketTypeEnum>();
        auto result = metaEnum.valueToKey(marketTypeEnum);
        if(result == nullptr)
            return QByteArray();
        return result;
    }
};
// Q_DECLARE_METATYPE(MarketType::MarketTypeEnum)

#endif // MARKETTYPE_H
