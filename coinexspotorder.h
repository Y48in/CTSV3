#ifndef COINEXSPOTORDER_H
#define COINEXSPOTORDER_H

#include <QObject>

class CoinExSpotOrder : public QObject
{
    Q_OBJECT
public:
    explicit CoinExSpotOrder(QObject *parent = nullptr);

signals:
};

#endif // COINEXSPOTORDER_H
