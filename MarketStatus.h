#ifndef MARKETSTATUS_H
#define MARKETSTATUS_H

#include "QObject"

class MarketStatus : public QObject
{
    Q_OBJECT
public:
    enum MarketStatusEnum {
        // Skyrocketing,
        Rising,
        Standstill,
        Falling,
        // Freefalling
    };
    Q_ENUM(MarketStatusEnum)
};
// Q_DECLARE_METATYPE(MarketStatus::MarketStatusEnum)

#endif // MARKETSTATUS_H
