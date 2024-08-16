#ifndef CURRENCY_H
#define CURRENCY_H

#include <QObject>
#include <QMetaType>
#include <QHash>
#include <QMetaEnum>

// IMPORTANT: dynamic changes to enum evaluations or coinType evaluations are not allowed (base balance manager implementation WILL crash!). Unless you reset all prices for it AFTER your changes

class CurrencyName : public QObject
{
    Q_OBJECT
public:
    enum CurrencyNameEnum {
        BTC,
        USDT,
        Unknown
    };
    Q_ENUM(CurrencyNameEnum)

    static CurrencyNameEnum getNameEnum(QByteArrayView nameString)
    {
        static QMetaEnum metaEnum = QMetaEnum::fromType<CurrencyNameEnum>();
        bool ok;
        int result = metaEnum.keyToValue(nameString.constData(), &ok);
        if(!ok)
            return CurrencyName::Unknown;
        return static_cast<CurrencyNameEnum>(result);
    }
    static QByteArray getNameString(CurrencyNameEnum nameEnum)
    {
        static QMetaEnum metaEnum = QMetaEnum::fromType<CurrencyNameEnum>();
        auto result = metaEnum.valueToKey(nameEnum);
        if(result == nullptr)
            return QByteArray();
        return result;
    }
};
Q_DECLARE_METATYPE(CurrencyName::CurrencyNameEnum)

class CoinType : public QObject
{
    Q_OBJECT
public:
    enum CoinTypeEnum {
        StableCoin,
        BackedCoin,
        ShitCoin,
    };
    Q_ENUM(CoinTypeEnum)

    constexpr static CoinType::CoinTypeEnum getCoinType(CurrencyName::CurrencyNameEnum currency)
    {
        switch (currency) {
        case CurrencyName::BTC:
            return CoinType::BackedCoin;
            break;
        case CurrencyName::USDT:
            return CoinType::StableCoin;
            break;
        default:
            return CoinType::ShitCoin;
        }
    }
};
Q_DECLARE_METATYPE(CoinType::CoinTypeEnum)

struct Currency
{
    Currency() = default;
    Currency(CurrencyName::CurrencyNameEnum nameEnum) : nameEnum(nameEnum)
    {
        type = CoinType::getCoinType(nameEnum);
        nameString = CurrencyName::getNameString(nameEnum);
    }
    Currency(QString nameString) : nameString(nameString)
    {
        nameEnum = CurrencyName::getNameEnum(nameString.toUtf8());
        type = CoinType::getCoinType(nameEnum);
    }
    CurrencyName::CurrencyNameEnum nameEnum {CurrencyName::Unknown};
    CoinType::CoinTypeEnum type {CoinType::ShitCoin};
    QString nameString;

    // QString toString() const
    // {
    //     static QMetaEnum metaEnum = QMetaEnum::fromType<CurrencyName::CurrencyNameEnum>();
    //     return nameString/*QStringLiteral("%1").arg(nameEnum == CurrencyName::Unknown ? QStringLiteral("%1(u)").arg(nameString) : metaEnum.valueToKey(nameEnum))*/;
    // }
};

inline bool operator==(const Currency &first, const Currency &second)
{
    if(first.nameEnum == CurrencyName::Unknown && second.nameEnum == CurrencyName::Unknown)
    {
        return first.nameString == second.nameString;
    }
    else
        return first.nameEnum == second.nameEnum;
    // return first.nameString == second.nameString;
}

inline bool operator!=(const Currency &first, const Currency &second)
{
    return !(first == second);
}

inline size_t qHash(const Currency &key, size_t seed = 0)
{
    if(key.nameEnum == CurrencyName::Unknown)
        return qHashMulti(seed, key.nameString);
    else
        return qHashMulti(seed, key.nameEnum);
    // return qHashMulti(seed, key.nameString);
}


struct CurrencyAmountPair
{
    CurrencyAmountPair() = default;
    CurrencyAmountPair(Currency currency, double amount)
        : currency{currency}, amount{amount}
    {}
    Currency currency;
    double amount;
};

#endif // CURRENCY_H
