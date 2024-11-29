#ifndef BODYCONFIRMATIONCANDLESTICKAMODULE_H
#define BODYCONFIRMATIONCANDLESTICKAMODULE_H

#include "ICandleStickaModule.h"

class BodyConfirmationCandleStickaModule : public ICandleStickaModule
{
public:
    BodyConfirmationCandleStickaModule();

    // ICandleStickaModule interface
public:
    CandleStickaModuleType::CandleStickaModuleTypeEnum moduleType() const;
    void checkPattern(const QMap<QDateTime, CandleData> &candlesToCheck);
    bool isPatternDetected() const;
    OrderSide::OrderSideEnum side() const;
    quint32 minRequiredCandles() const;

private:
    bool m_isDetectedOnLastCandle {false};
    // TODO: make it bidirectional
    OrderSide::OrderSideEnum m_side {OrderSide::Buy};
};

#endif // BODYCONFIRMATIONCANDLESTICKAMODULE_H
