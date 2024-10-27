#ifndef BROKERAPIREQUESTSECURITYTYPE_H
#define BROKERAPIREQUESTSECURITYTYPE_H

#include <QObject>

class BrokerAPIRequestSecurityType : public QObject
{
    Q_OBJECT
public:
    BrokerAPIRequestSecurityType(QObject *parent=nullptr){}
    enum BrokerAPIRequestSecurityTypeEnum
    {
        NONE,
        PRIVATE,
        APIKEY_ONLY
    };
    Q_ENUM(BrokerAPIRequestSecurityTypeEnum)
};
// Q_DECLARE_METATYPE(BrokerAPIRequestSecurityType::BrokerAPIRequestSecurityTypeEnum)

#endif // BROKERAPIREQUESTSECURITYTYPE_H
