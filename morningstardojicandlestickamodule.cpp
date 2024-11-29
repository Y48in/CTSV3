#include "morningstardojicandlestickamodule.h"
#include <ta_func.h>

MorningStarDojiCandleStickaModule::MorningStarDojiCandleStickaModule() {}

CandleStickaModuleType::CandleStickaModuleTypeEnum MorningStarDojiCandleStickaModule::moduleType() const
{
    return CandleStickaModuleType::MorningStarDoji;
}

void MorningStarDojiCandleStickaModule::checkPattern(const QMap<QDateTime, CandleData> &candlesToCheck)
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
    auto retCode = TA_CDLMORNINGDOJISTAR(0,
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

bool MorningStarDojiCandleStickaModule::isPatternDetected() const
{
    return m_isDetectedOnLastCandle;
}

OrderSide::OrderSideEnum MorningStarDojiCandleStickaModule::side() const
{
    return m_side;
}

quint32 MorningStarDojiCandleStickaModule::minRequiredCandles() const
{
    return 3;
}
