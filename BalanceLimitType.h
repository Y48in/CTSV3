#ifndef BALANCELIMITTYPE_H
#define BALANCELIMITTYPE_H

#include <QObject>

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

class BalanceLimitApplyType : public QObject
{
    Q_OBJECT
public:
    BalanceLimitApplyType(QObject *parent=nullptr){}
    enum BalanceLimitApplyTypeEnum
    {
        ApplyOwnLimit,
        FollowUnspecifiedGlobalLimits,
        // this will still apply global limits, it just bypasses unspecified limits
        DoNotApplyLimit
    };
    Q_ENUM(BalanceLimitApplyTypeEnum)
};

#endif // BALANCELIMITTYPE_H
