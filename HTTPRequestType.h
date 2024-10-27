#ifndef HTTPREQUESTTYPE_H
#define HTTPREQUESTTYPE_H

#include <QObject>
#include <QMetaEnum>

class HTTPRequestType : public QObject
{
    Q_OBJECT
public:
    HTTPRequestType(QObject *parent=nullptr){}
    enum HTTPRequestTypeEnum
    {
        GET,
        POST,
        PUT
    };
    Q_ENUM(HTTPRequestTypeEnum)
};
// Q_DECLARE_METATYPE(HTTPRequestType::HTTPRequestTypeEnum)

#endif // HTTPREQUESTTYPE_H
