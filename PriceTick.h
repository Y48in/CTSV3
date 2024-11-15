#ifndef PRICETICK_H
#define PRICETICK_H

#include <QObject>
#include <QDateTime>
#include <QtGlobal>

#include "ReliableDouble.h"

class PriceTick : public QObject
{
    Q_OBJECT
public:
    explicit PriceTick(QDateTime registerTime, double price, quint64 id, QObject *parent = nullptr)
        : QObject{parent}
        , m_registerTime(registerTime)
        , m_price{price}
        , m_id{id}
    {};
    QDateTime registerTime() const {return m_registerTime;}
    double elapsedHour(QDateTime laterTime) const {return m_registerTime.msecsTo(laterTime)/static_cast<double>(1000*60*60);}
    qint64 elapsedMsec(QDateTime laterTime) const {return m_registerTime.msecsTo(laterTime);}
    ReliableDouble price() const {return m_price;}
    quint64 id() const {return m_id;}

signals:

private:
    QDateTime m_registerTime;
    ReliableDouble m_price;
    quint64 m_id;
};

#endif // PRICETICK_H
