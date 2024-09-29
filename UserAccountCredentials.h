#ifndef USERACCOUNTCREDENTIALS_H
#define USERACCOUNTCREDENTIALS_H

#include <QtGlobal>
#include <QString>
#include <QHash>

struct UserAccountCredentials
{
    QString uniqueID;
    QString username;
};

inline bool operator==(const UserAccountCredentials &first, const UserAccountCredentials &second)
{
    return first.uniqueID == second.uniqueID;
}

inline size_t qHash(const UserAccountCredentials &key, size_t seed = 0)
{
    return qHashMulti(seed, key.uniqueID);
}


#endif // USERACCOUNTCREDENTIALS_H
