#ifndef BOXMOVINGMINIMUMCANDLEOBSERVERMODULE_H
#define BOXMOVINGMINIMUMCANDLEOBSERVERMODULE_H

#include <QMap>
#include <QDateTime>
#include <QtGlobal>
#include <set>

#include "ICandleObserverModule.h"
#include "ReliableDouble.h"

class BoxMovingMinimumCandleObserverModule : public ICandleObserverModule
{
public:
    BoxMovingMinimumCandleObserverModule();
    struct BoxBox {
        std::set<ReliableDouble> levels;
        quint32 maxLevels {100};
    };

    // ICandleObserverModule interface
public:
    CandleObserverModuleType::CandleObserverModuleTypeEnum moduleType() const;
    void setCandleSource(QMap<QDateTime, CandleData> *candleSource);
    void onNewLastCandle();
    void onFirstEntryRemoved(QDateTime candleTime, CandleData removedCandle);

    void addBox(quint32 boxLength);
    void removeBox(quint32 boxLength);
    void clearLevels(quint32 boxLength);

    std::set<ReliableDouble> levels(quint32 boxLength) const;
    bool hasLevels(quint32 boxLength) const;
    double lastLevel(quint32 boxLength) const;

private:
    QMap<QDateTime, CandleData> *m_candleSource;
    QHash<quint32, BoxBox> m_boxes;
};

#endif // BOXMOVINGMINIMUMCANDLEOBSERVERMODULE_H
