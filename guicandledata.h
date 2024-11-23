#ifndef GUICANDLEDATA_H
#define GUICANDLEDATA_H

#include <QObject>
#include <QQmlEngine>

#include "CandleData.h"

class GUICandleData : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
public:
    explicit GUICandleData(QObject *parent = nullptr);

    CandleData candleData() const;
    void setCandleData(const CandleData &newCandleData);

    qreal openPrice() const;
    void setOpenPrice(qreal newOpenPrice);

    qreal highestPrice() const;
    void setHighestPrice(qreal newHighestPrice);

    qreal lowestPrice() const;
    void setLowestPrice(qreal newLowestPrice);

    qreal closePrice() const;
    void setClosePrice(qreal newClosePrice);

    qreal baseVolume() const;
    void setBaseVolume(qreal newBaseVolume);

    qreal quoteVolume() const;
    void setQuoteVolume(qreal newQuoteVolume);

    Q_PROPERTY(qreal openPrice READ openPrice WRITE setOpenPrice NOTIFY openPriceChanged FINAL)
    Q_PROPERTY(qreal highestPrice READ highestPrice WRITE setHighestPrice NOTIFY highestPriceChanged FINAL)
    Q_PROPERTY(qreal lowestPrice READ lowestPrice WRITE setLowestPrice NOTIFY lowestPriceChanged FINAL)
    Q_PROPERTY(qreal closePrice READ closePrice WRITE setClosePrice NOTIFY closePriceChanged FINAL)
    Q_PROPERTY(qreal baseVolume READ baseVolume WRITE setBaseVolume NOTIFY baseVolumeChanged FINAL)
    Q_PROPERTY(qreal quoteVolume READ quoteVolume WRITE setQuoteVolume NOTIFY quoteVolumeChanged FINAL)

signals:
    void openPriceChanged();
    void highestPriceChanged();
    void lowestPriceChanged();
    void closePriceChanged();
    void baseVolumeChanged();
    void quoteVolumeChanged();

private:
    CandleData m_candleData;
    void emitAllChangedSignals();
};

#endif // GUICANDLEDATA_H
