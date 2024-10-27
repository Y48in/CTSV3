#ifndef MARKETTYPE_H
#define MARKETTYPE_H

#include <QObject>
#include <QMetaEnum>

class MarketType : public QObject
{
    Q_OBJECT
public:
    MarketType(QObject *parent=nullptr){}
    enum MarketTypeEnum
    {
        Spot,
        Margin,
        // Future,
    };
    Q_ENUM(MarketTypeEnum)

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
