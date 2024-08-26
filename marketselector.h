#ifndef MARKETSELECTOR_H
#define MARKETSELECTOR_H

#include <QObject>

// the output of this class will be directly given to trade on the respective pairs
class MarketSelector : public QObject
{
    Q_OBJECT
public:
    explicit MarketSelector(QObject *parent = nullptr);

signals:
};

#endif // MARKETSELECTOR_H
