#include "morningstarcandlestickamodule.h"
#include <ta_func.h>

MorningStarCandleStickaModule::MorningStarCandleStickaModule() {}


CandleStickaModuleType::CandleStickaModuleTypeEnum MorningStarCandleStickaModule::moduleType() const
{
    return CandleStickaModuleType::MorningStar;
}

void MorningStarCandleStickaModule::checkPattern(const QMap<QDateTime, CandleData> &candlesToCheck)
{
    m_isDetectedOnLastCandle = false;
    if(candlesToCheck.size() < 3)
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
    auto thirdCandle = std::prev(candlesToCheck.cend(), 1);
    auto secondCandle = std::prev(candlesToCheck.cend(), 2);
    auto firstCandle = std::prev(candlesToCheck.cend(), 3);
    addCandle(*firstCandle);
    addCandle(*secondCandle);
    addCandle(*thirdCandle);
    outInt.resize(3);
    int outBegIdx, outNBElement;
    auto retCode = TA_CDLMORNINGSTAR(0,
                                     2,
                                     inOpen.constData(),
                                     inHigh.constData(),
                                     inLow.constData(),
                                     inClose.constData(),
                                     0.3,
                                     &outBegIdx,
                                     &outNBElement,
                                     outInt.data());
    for(const auto &value : outInt)
    {
        if(value != 0)
            m_isDetectedOnLastCandle = true;
    }
}

bool MorningStarCandleStickaModule::isPatternDetected() const
{
    return m_isDetectedOnLastCandle;
}

OrderSide::OrderSideEnum MorningStarCandleStickaModule::side() const
{
    return m_side;
}

quint32 MorningStarCandleStickaModule::minRequiredCandles() const
{
    return 3;
}
