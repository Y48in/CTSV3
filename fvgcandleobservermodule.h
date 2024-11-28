#ifndef FVGCANDLEOBSERVERMODULE_H
#define FVGCANDLEOBSERVERMODULE_H

#include <QMap>

#include "ICandleObserverModule.h"
#include "ReliableDouble.h"

class FVGCandleObserverModule : public ICandleObserverModule
{
public:
    FVGCandleObserverModule();
    struct FVGLevel {
        double botLevel;
        double topLevel;
    };

    CandleObserverModuleType::CandleObserverModuleTypeEnum moduleType() const;
    void setCandleSource(QMap<QDateTime, CandleData> *candleSource);
    void onNewLastCandle();
    void onFirstEntryRemoved(QDateTime candleTime, CandleData removedCandle);

    const QMap<ReliableDouble, FVGLevel> &greenLevels() const;
    const QMap<ReliableDouble, FVGLevel> &redLevels() const;

private:
    QMap<QDateTime, CandleData> *m_candleSource;
    void findAllFVGsInSource();

    // key: bot level
    QMap<ReliableDouble, FVGLevel> m_greenLevels;
    // key: top Level
    QMap<ReliableDouble, FVGLevel> m_redLevels;
};

#endif // FVGCANDLEOBSERVERMODULE_H
