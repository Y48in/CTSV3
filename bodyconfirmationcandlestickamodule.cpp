#include "bodyconfirmationcandlestickamodule.h"

BodyConfirmationCandleStickaModule::BodyConfirmationCandleStickaModule() {}


CandleStickaModuleType::CandleStickaModuleTypeEnum BodyConfirmationCandleStickaModule::moduleType() const
{
    return CandleStickaModuleType::BodyConfirmation;
}

void BodyConfirmationCandleStickaModule::checkPattern(const QMap<QDateTime, CandleData> &candlesToCheck)
{
    m_isDetectedOnLastCandle = false;
    if(candlesToCheck.size() < 2)
        return;
    auto it = std::prev(candlesToCheck.cend(), 1);
    const auto &secondCandle = *it;
    --it;
    const auto &firstCandle = *it;
    auto isGreen = [](const CandleData &candleData) {
        return candleData.closePrice > candleData.openPrice;
    };
    if(!isGreen(secondCandle) || isGreen(firstCandle))
        return;
    if(secondCandle.closePrice < (0.5)*(firstCandle.highestPrice + firstCandle.lowestPrice))
        return;
    m_isDetectedOnLastCandle = true;
}

bool BodyConfirmationCandleStickaModule::isPatternDetected() const
{
    return m_isDetectedOnLastCandle;
}

OrderSide::OrderSideEnum BodyConfirmationCandleStickaModule::side() const
{
    return m_side;
}

quint32 BodyConfirmationCandleStickaModule::minRequiredCandles() const
{
    return 2;
}
