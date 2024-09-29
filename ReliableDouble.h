#ifndef RELIABLEDOUBLE_H
#define RELIABLEDOUBLE_H

#include <QtGlobal>

struct ReliableDouble
{
    ReliableDouble() = default;
    ReliableDouble(double price)
        : value(price)
    {}
    double value;
    operator double() const
    {
        return value;
    }
    bool operator==(const ReliableDouble &e2) const
    {
        return qFuzzyCompare(value, e2.value);
    }
    bool operator<(const ReliableDouble &e2) const
    {
        if(qFuzzyCompare(value, e2.value))
            return false;
        return value < e2.value;
    }
};

#endif // RELIABLEDOUBLE_H
