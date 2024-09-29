#ifndef RATELIMIT_H
#define RATELIMIT_H

#include <QObject>
#include <QTimer>
#include <QtGlobal>
#include <QDateTime>

class RateLimit : public QObject
{
    Q_OBJECT
public:
    explicit RateLimit(int rateLimitIntervalMS, quint32 maxLimit, float coefficientModifier = 1, QObject *parent = nullptr)
        : QObject{parent}
        , m_rateLimitIntervalMS(rateLimitIntervalMS)
        , m_maxLimit(maxLimit)
        , m_coefficientModifier(coefficientModifier)
    {
        rateLimitTimer.setSingleShot(true);
        QObject::connect(&rateLimitTimer, &QTimer::timeout, this, [&]() {
            m_limitReached = false;
            m_currentUsedLimit = 0;
            emit rateLimitReset();
            setTimerToGoOffAtNextInterval();
        });
        setTimerToGoOffAtNextInterval();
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
        return m_rateLimitIntervalMS;
    }
    int msecsToReset() const
    {
        return rateLimitTimer.remainingTime();
    }
    void setMSecsToReset(int msecs)
    {
        rateLimitTimer.stop();
        rateLimitTimer.setInterval(msecs);
        rateLimitTimer.start();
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
    void setTimerToGoOffAtNextInterval()
    {
        QDateTime currentDateTime = QDateTime::currentDateTimeUtc();
        QDateTime targetDateTime;
        if(m_rateLimitIntervalMS >= 1000*3600*24) // day
        {
            targetDateTime = currentDateTime;
            targetDateTime.setTime(QTime(0, 0, 0));
            targetDateTime = targetDateTime.addDays(m_rateLimitIntervalMS / 1000*3600*24); // NOTE: since this is usually 1 day, we haven't written the logic to track multiple days in a month or year. update this logic if exchange specifies rules for it
        }
        else if(m_rateLimitIntervalMS >= 1000*3600) // hour
        {
            int hourInterval = m_rateLimitIntervalMS/(1000*3600);
            QTime currentTime = currentDateTime.time();
            int startOfThisHourInterval = currentTime.hour()/hourInterval; // to remove decimal part
            startOfThisHourInterval *= hourInterval;
            targetDateTime = currentDateTime;
            targetDateTime.setTime(QTime(startOfThisHourInterval, 0, 0));
            targetDateTime = targetDateTime.addSecs(hourInterval*3600);
        }
        else if(m_rateLimitIntervalMS >= 1000*60) // minute
        {
            int minuteInterval = m_rateLimitIntervalMS/(1000*60);
            QTime currentTime = currentDateTime.time();
            int startOfThisMinuteInterval = currentTime.minute()/minuteInterval; // to remove decimal part
            startOfThisMinuteInterval *= minuteInterval;
            targetDateTime = currentDateTime;
            targetDateTime.setTime(QTime(currentTime.hour(), startOfThisMinuteInterval, 0));
            targetDateTime = targetDateTime.addSecs(minuteInterval*60);
        }
        else if(m_rateLimitIntervalMS >= 1000) // second
        {
            int secondInterval = m_rateLimitIntervalMS/(1000);
            QTime currentTime = currentDateTime.time();
            int startOfThisSecondInterval = currentTime.second()/secondInterval; // to remove decimal part
            startOfThisSecondInterval *= secondInterval;
            targetDateTime = currentDateTime;
            targetDateTime.setTime(QTime(currentTime.hour(), currentTime.minute(), startOfThisSecondInterval));
            targetDateTime = targetDateTime.addSecs(secondInterval);
        }
        else
        {
            targetDateTime = currentDateTime;
            targetDateTime = targetDateTime.addMSecs(m_rateLimitIntervalMS);
        }
        rateLimitTimer.setInterval(currentDateTime.msecsTo(targetDateTime));
        rateLimitTimer.start();
    }
    bool m_limitReached {false};
    int m_rateLimitIntervalMS;
    QTimer rateLimitTimer {this};
    quint32 m_currentUsedLimit {0};
    quint32 m_maxLimit;
    float m_coefficientModifier;
};

#endif // RATELIMIT_H
