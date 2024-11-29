#include "haramicrosscandlestickamodule.h"
#include <ta_func.h>

HaramiCrossCandleStickaModule::HaramiCrossCandleStickaModule() {}


CandleStickaModuleType::CandleStickaModuleTypeEnum HaramiCrossCandleStickaModule::moduleType() const
{
    return CandleStickaModuleType::HaramiCross;
}

void HaramiCrossCandleStickaModule::checkPattern(const QMap<QDateTime, CandleData> &candlesToCheck)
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
    auto retCode = TA_CDLHARAMICROSS(0,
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

bool HaramiCrossCandleStickaModule::isPatternDetected() const
{
    return m_isDetectedOnLastCandle;
}

OrderSide::OrderSideEnum HaramiCrossCandleStickaModule::side() const
{
    return m_side;
}

quint32 HaramiCrossCandleStickaModule::minRequiredCandles() const
{
    return 2;
}
