#ifndef ICANDLEOBSERVERMODULE_H
#define ICANDLEOBSERVERMODULE_H

#include <QtGlobal>
#include <QMap>
#include <QDateTime>

#include "CandleData.h"

#include <QObject>
class CandleObserverModuleType : public QObject
{
    Q_OBJECT
public:
    enum CandleObserverModuleTypeEnum {
        CandleStickaModuleManager,
        FVG,
        BoxMovingMinimum,
        EMA
    };
    Q_ENUM(CandleObserverModuleTypeEnum)
};

class ICandleObserverModule
{
public:
    virtual ~ICandleObserverModule() {}
    virtual CandleObserverModuleType::CandleObserverModuleTypeEnum moduleType() const = 0;

    // virtual quint32 minimumRequiredCandleCount() const = 0;
    virtual void setCandleSource(QMap<QDateTime, CandleData> *candleSource) = 0;
    virtual void onNewLastCandle() = 0;
    virtual void onFirstEntryRemoved(QDateTime candleTime, CandleData removedCandle) = 0;
    // virtual void onCandlesCleared() = 0;
};

#endif // ICANDLEOBSERVERMODULE_H
