#include "guicandledata.h"

GUICandleData::GUICandleData(QObject *parent)
    : QObject{parent}
{}

CandleData GUICandleData::candleData() const
{
    return m_candleData;
}

void GUICandleData::setCandleData(const CandleData &newCandleData)
{
    m_candleData = newCandleData;
    emitAllChangedSignals();
}

qreal GUICandleData::openPrice() const
{
    return m_candleData.openPrice;
}

void GUICandleData::setOpenPrice(qreal newOpenPrice)
{
    if (qFuzzyCompare(m_candleData.openPrice, newOpenPrice))
        return;
    m_candleData.openPrice = newOpenPrice;
    emit openPriceChanged();
}

qreal GUICandleData::highestPrice() const
{
    return m_candleData.highestPrice;
}

void GUICandleData::setHighestPrice(qreal newHighestPrice)
{
    if (qFuzzyCompare(m_candleData.highestPrice, newHighestPrice))
        return;
    m_candleData.highestPrice = newHighestPrice;
    emit highestPriceChanged();
}

qreal GUICandleData::lowestPrice() const
{
    return m_candleData.lowestPrice;
}

void GUICandleData::setLowestPrice(qreal newLowestPrice)
{
    if (qFuzzyCompare(m_candleData.lowestPrice, newLowestPrice))
        return;
    m_candleData.lowestPrice = newLowestPrice;
    emit lowestPriceChanged();
}

qreal GUICandleData::closePrice() const
{
    return m_candleData.closePrice;
}

void GUICandleData::setClosePrice(qreal newClosePrice)
{
    if (qFuzzyCompare(m_candleData.closePrice, newClosePrice))
        return;
    m_candleData.closePrice = newClosePrice;
    emit closePriceChanged();
}

qreal GUICandleData::baseVolume() const
{
    return m_candleData.baseVolume;
}

void GUICandleData::setBaseVolume(qreal newBaseVolume)
{
    if (qFuzzyCompare(m_candleData.baseVolume, newBaseVolume))
        return;
    m_candleData.baseVolume = newBaseVolume;
    emit baseVolumeChanged();
}

qreal GUICandleData::quoteVolume() const
{
    return m_candleData.quoteVolume;
}

void GUICandleData::setQuoteVolume(qreal newQuoteVolume)
{
    if (qFuzzyCompare(m_candleData.quoteVolume, newQuoteVolume))
        return;
    m_candleData.quoteVolume = newQuoteVolume;
    emit quoteVolumeChanged();
}

void GUICandleData::emitAllChangedSignals()
{
    emit openPriceChanged();
    emit highestPriceChanged();
    emit lowestPriceChanged();
    emit closePriceChanged();
    emit baseVolumeChanged();
    emit quoteVolumeChanged();
}
