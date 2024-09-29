#ifndef BROKERENDPOINT_H
#define BROKERENDPOINT_H

#include <QtGlobal>
#include <QUrl>
#include <QHash>
#include <QSet>

#include "BrokerEnvironment.h"
#include "MarketType.h"

struct BrokerEndpoint
{
    BrokerEndpoint(QUrl url) : url(url) {}
    BrokerEndpoint(){}
    QUrl url;
    qint64 latencyMS {-1};
    BrokerEnvironment::BrokerEnvironmentEnum environment {BrokerEnvironment::MainNet};
    MarketType::MarketTypeEnum market;
    bool operator==(const BrokerEndpoint &other) const
    {
        return url == other.url;
    }
};
inline size_t qHash(const BrokerEndpoint &key, size_t seed = 0)
{
    return qHashMulti(seed, key.url);
}

#endif // BROKERENDPOINT_H
