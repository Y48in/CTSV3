#ifndef BROKERACCOUNTCREDENTIALS_H
#define BROKERACCOUNTCREDENTIALS_H

#include <QByteArray>
#include <QHash>

struct BrokerAccountCredentials {
    // NOTE: APIKey must be at least 4 characters. reject keys shorter than that (used in logs and hashing)
    QByteArray apiKey;
    QByteArray secretKey;
    bool isNull() const {
        return apiKey.isNull();
    }
    QString toShortString() const {
        if(apiKey.size() < 4)
            return QString();
        return apiKey.last(4);
    }
};

inline bool operator==(const BrokerAccountCredentials &first, const BrokerAccountCredentials &second)
{
    return first.apiKey == second.apiKey;
}

inline size_t qHash(const BrokerAccountCredentials &key, size_t seed = 0)
{
    return qHashMulti(seed, key.apiKey.last(4));
}

#endif // BROKERACCOUNTCREDENTIALS_H
