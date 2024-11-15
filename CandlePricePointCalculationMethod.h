#ifndef CANDLEPRICEPOINTCALCULATIONMETHOD_H
#define CANDLEPRICEPOINTCALCULATIONMETHOD_H

#include <QObject>

class CandlePricePointCalculationMethod : public QObject
{
    Q_OBJECT
public:
    enum CandlePricePointCalculationMethodEnum {
        Open,
        Close,
        HLC3
    };
    Q_ENUM(CandlePricePointCalculationMethodEnum)
};

#endif // CANDLEPRICEPOINTCALCULATIONMETHOD_H
