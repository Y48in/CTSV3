#ifndef IPRICEMODULE_H
#define IPRICEMODULE_H

#include <QDateTime>

class IPriceModule
{
public:
    virtual ~IPriceModule(){}

    virtual void onNewPrice(QDateTime priceTime, double price) = 0;
};

#endif // IPRICEMODULE_H
