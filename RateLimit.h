#ifndef RATELIMIT_H
#define RATELIMIT_H

#include <QObject>
#include <QtGlobal>
#include <QDateTime>

#include "deterministictimer.h"

class RateLimit : public QObject
{
    Q_OBJECT
public:
    explicit RateLimit(int rateLimitIntervalMS, quint32 maxLimit, float coefficientModifier = 1, QObject *parent = nullptr)
        : QObject{parent}
        , rateLimitTimer(rateLimitIntervalMS)
        , m_maxLimit(maxLimit)
        , m_coefficientModifier(coefficientModifier)
    {
        QObject::connect(&rateLimitTimer, &DeterministicTimer::timeout, this, [&]() {
            m_limitReached = false;
            m_currentUsedLimit = 0;
            emit rateLimitReset();
        });
    }
    bool canUseLimit(quint32 amount)
    {
        if(m_limitReached)
            return false;
        if(m_currentUsedLimit + amount > static_cast<quint32>(m_coefficientModifier*m_maxLimit))
        {
            m_limitReached = true;
            emit rateLimitReached();
            return false;
        }
        return true;
    }
    void useLimit(quint32 amount)
    {
        m_currentUsedLimit += amount;
        if(m_currentUsedLimit > static_cast<quint32>(m_coefficientModifier*m_maxLimit) && !m_limitReached)
        {
            m_limitReached = true;
            emit rateLimitReached();
        }
    }
    int intervalMS() const
    {
        return rateLimitTimer.intervalMS();
    }
    int msecsToReset() const
    {
        return rateLimitTimer.msecsToReset();
    }
    void setMSecsToReset(int msecs)
    {
        rateLimitTimer.setMSecsToReset(msecs);
    }
    quint32 currentUsedLimit() const
    {
        return m_currentUsedLimit;
    }
    void setCurrentUsedLimit(quint32 newCurrentUsedLimit)
    {
        m_currentUsedLimit = newCurrentUsedLimit;
    }
    bool limitReached() const
    {
        return m_limitReached;
    }
    void setLimitReached(bool newLimitReached)
    {
        if(m_limitReached == newLimitReached)
            return;
        m_limitReached = newLimitReached;
        if(m_limitReached)
            emit rateLimitReached();
        else
            emit rateLimitReset();
    }
    quint32 maxLimit() const
    {
        return m_maxLimit;
    }
    void setMaxLimit(quint32 newMaxLimit)
    {
        m_maxLimit = newMaxLimit;
        if(m_currentUsedLimit > static_cast<quint32>(m_coefficientModifier*m_maxLimit) && !m_limitReached)
        {
            m_limitReached = true;
            emit rateLimitReached();
        }
    }
    float coefficientModifier() const
    {
        return m_coefficientModifier;
    }
    void setCoefficientModifier(float newCoefficientModifier)
    {
        m_coefficientModifier = newCoefficientModifier;
    }
signals:
    void rateLimitReached();
    void rateLimitReset();
private:
    bool m_limitReached {false};
    DeterministicTimer rateLimitTimer;
    quint32 m_currentUsedLimit {0};
    quint32 m_maxLimit;
    float m_coefficientModifier;
};

#endif // RATELIMIT_H
