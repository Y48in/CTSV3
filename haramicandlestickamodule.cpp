#include "haramicandlestickamodule.h"
#include <ta_func.h>

HaramiCandleStickaModule::HaramiCandleStickaModule() {}


CandleStickaModuleType::CandleStickaModuleTypeEnum HaramiCandleStickaModule::moduleType() const
{
    return CandleStickaModuleType::Harami;
}

void HaramiCandleStickaModule::checkPattern(const QMap<QDateTime, CandleData> &candlesToCheck)
{
    m_isDetectedOnLastCandle = false;
    if(candlesToCheck.size() < 2)
        return;
    QList<int> outInt;
    QList<double> inOpen;
    QList<double> inHigh;
    QList<double> inLow;
    QList<double> inClose;
    auto addCandle = [&](const CandleData &candle) {
        inOpen.append(candle.openPrice);
        inHigh.append(candle.highestPrice);
        inLow.append(candle.lowestPrice);
        inClose.append(candle.closePrice);
    };
    auto secondCandle = std::prev(candlesToCheck.cend(), 1);
    auto firstCandle = std::prev(candlesToCheck.cend(), 2);
    addCandle(*firstCandle);
    addCandle(*secondCandle);
    outInt.resize(2);
    int outBegIdx, outNBElement;
    auto retCode = TA_CDLHARAMI(0,
                                2,
                                inOpen.constData(),
                                inHigh.constData(),
                                inLow.constData(),
                                inClose.constData(),
                                &outBegIdx,
                                &outNBElement,
                                outInt.data());
    for(const auto &value : outInt)
    {
        if(value > 0)
        {
            m_side = OrderSide::Buy;
            m_isDetectedOnLastCandle = true;
        } else if(value < 0)
        {
            m_side = OrderSide::Sell;
            m_isDetectedOnLastCandle = true;
        }
    }
}

bool HaramiCandleStickaModule::isPatternDetected() const
{
    return m_isDetectedOnLastCandle;
}

OrderSide::OrderSideEnum HaramiCandleStickaModule::side() const
{
    return m_side;
}

quint32 HaramiCandleStickaModule::minRequiredCandles() const
{
    return 2;
}
