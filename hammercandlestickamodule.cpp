#include "hammercandlestickamodule.h"

HammerCandleStickaModule::HammerCandleStickaModule() {}


CandleStickaModuleType::CandleStickaModuleTypeEnum HammerCandleStickaModule::moduleType() const
{
    return CandleStickaModuleType::Hammer;
}

void HammerCandleStickaModule::checkPattern(const QMap<QDateTime, CandleData> &candlesToCheck)
{
    m_isDetectedOnLastCandle = false;
    if(candlesToCheck.size() < 2)
        return;
    const auto &lastCandle = candlesToCheck.last();
    double body = std::abs(lastCandle.closePrice - lastCandle.openPrice);
    double height = std::abs(lastCandle.highestPrice - lastCandle.lowestPrice);
    double upperShadow = std::abs(lastCandle.highestPrice - std::max(lastCandle.openPrice, lastCandle.closePrice));
    double lowerShadow = std::abs(lastCandle.lowestPrice - std::min(lastCandle.openPrice, lastCandle.closePrice));
    if(body/height > 0.3)
        return;
    bool isGreen = lastCandle.closePrice > lastCandle.openPrice;
    if(isGreen)
        m_side = OrderSide::Buy;
    else
        m_side = OrderSide::Sell;

    auto previousCandle = std::prev(candlesToCheck.cend(), 2);
    bool previousCandleIsRed = previousCandle->closePrice < previousCandle->openPrice;
    if(isGreen && !previousCandleIsRed)
        return;
    if(!isGreen && previousCandleIsRed)
        return;
    if(std::max(upperShadow, lowerShadow)/std::min(upperShadow, lowerShadow) < 4)
        return;
    m_isDetectedOnLastCandle = true;
}

bool HammerCandleStickaModule::isPatternDetected() const
{
    return m_isDetectedOnLastCandle;
}

OrderSide::OrderSideEnum HammerCandleStickaModule::side() const
{
    return m_side;
}

quint32 HammerCandleStickaModule::minRequiredCandles() const
{
    return 2;
}
