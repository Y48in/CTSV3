#ifndef BALANCELIMITTYPE_H
#define BALANCELIMITTYPE_H

#include <QObject>
#include <QMetaType>

class BalanceLimitType : public QObject
{
    Q_OBJECT
public:
    BalanceLimitType(QObject *parent=nullptr){}
    enum BalanceLimitTypeEnum
    {
        RawReferenceAmount,
        FractionOfTotalAssets,
        FractionOfInitialInvestment
    };
    Q_ENUM(BalanceLimitTypeEnum)
};
Q_DECLARE_METATYPE(BalanceLimitType::BalanceLimitTypeEnum)

#endif // BALANCELIMITTYPE_H
