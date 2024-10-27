#ifndef BINGXTIMEINFORCE_H
#define BINGXTIMEINFORCE_H

#include <QObject>

class BingXTimeInForce : public QObject
{
    Q_OBJECT
public:
    BingXTimeInForce(QObject *parent=nullptr){}
    enum BingXTimeInForceEnum
    {
        PostOnly,
        GTC, // default
        IOC,
    };
    Q_ENUM(BingXTimeInForceEnum)
};
// Q_DECLARE_METATYPE(BingXTimeInForce::BingXTimeInForceEnum)

#endif // BINGXTIMEINFORCE_H
