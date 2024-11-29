#include "marubozucandlestickamodule.h"
#include <ta_func.h>

MarubozuCandleStickaModule::MarubozuCandleStickaModule() {}


CandleStickaModuleType::CandleStickaModuleTypeEnum MarubozuCandleStickaModule::moduleType() const
{
    return CandleStickaModuleType::Marubozu;
}

void MarubozuCandleStickaModule::checkPattern(const QMap<QDateTime, CandleData> &candlesToCheck)
{
    m_isDetectedOnLastCandle = false;
    if(candlesToCheck.size() < 1)
        return;
    const auto &lastCandle = candlesToCheck.last();
    bool isGreen = lastCandle.closePrice > lastCandle.openPrice;
    m_side = isGreen ? OrderSide::Buy : OrderSide::Sell;
    double body = std::max(lastCandle.closePrice, lastCandle.openPrice) - std::min(lastCandle.closePrice, lastCandle.openPrice);
    double height = lastCandle.highestPrice - lastCandle.lowestPrice;
    if(body/height < 0.9)
        return;
    double highShadow = lastCandle.highestPrice - std::max(lastCandle.closePrice, lastCandle.openPrice);
    double lowShadow = std::min(lastCandle.closePrice, lastCandle.openPrice) - lastCandle.lowestPrice;
    if(isGreen)
    {
        if(highShadow/height > 0.05)
            return;
    }
    else
    {
        if(lowShadow/height > 0.05)
            return;
    }
    m_isDetectedOnLastCandle = true;
}

bool MarubozuCandleStickaModule::isPatternDetected() const
{
    return m_isDetectedOnLastCandle;
}

OrderSide::OrderSideEnum MarubozuCandleStickaModule::side() const
{
    return m_side;
}

quint32 MarubozuCandleStickaModule::minRequiredCandles() const
{
    return 1;
}
