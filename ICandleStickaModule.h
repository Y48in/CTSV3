#ifndef ICANDLESTICKAMODULE_H
#define ICANDLESTICKAMODULE_H

#include <QMap>
#include <QDateTime>

#include "CandleData.h"
#include "OrderSide.h"

#include <QObject>
class CandleStickaModuleType: public QObject
{
    Q_OBJECT
public:
    enum CandleStickaModuleTypeEnum {
        Hammer,
        MorningStar,
        MorningStarDoji,
        Marubozu,
        Harami,
        HaramiCross,
        Engulfing,
        BodyConfirmation,
    };
    Q_ENUM(CandleStickaModuleTypeEnum)
};

class ICandleStickaModule
{
public:
    virtual ~ICandleStickaModule() {}

    virtual CandleStickaModuleType::CandleStickaModuleTypeEnum moduleType() const = 0;
    virtual void checkPattern(const QMap<QDateTime, CandleData> &candlesToCheck) = 0;
    virtual bool isPatternDetected() const = 0;
    virtual OrderSide::OrderSideEnum side() const = 0;
    virtual quint32 minRequiredCandles() const = 0;
};

#endif // ICANDLESTICKAMODULE_H
