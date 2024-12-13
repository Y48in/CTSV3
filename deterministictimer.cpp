#include "deterministictimer.h"

DeterministicTimer::DeterministicTimer(int interval, QObject *parent)
    : QObject{parent}
    , m_intervalMS(interval)
{
    timer.setSingleShot(true);
    QObject::connect(&timer, &QTimer::timeout, this, [&]() {
        emit timeout();
        setTimerToGoOffAtNextInterval();
    });
    QTimer::singleShot(0, this, &DeterministicTimer::setTimerToGoOffAtNextInterval);
}

int DeterministicTimer::msecsToReset() const
{
    return timer.remainingTime();
}

void DeterministicTimer::setMSecsToReset(int msecs)
{
    timer.stop();
    timer.setInterval(msecs);
    timer.start();
}

void DeterministicTimer::setTimerToGoOffAtNextInterval()
{
    QDateTime currentDateTime = QDateTime::currentDateTimeUtc();
    QDateTime targetDateTime;
    if(m_intervalMS >= 1000*3600*24) // day
    {
        targetDateTime = currentDateTime;
        targetDateTime.setTime(QTime(0, 0, 0));
        targetDateTime = targetDateTime.addDays(m_intervalMS / 1000*3600*24); // NOTE: since this is usually 1 day, we haven't written the logic to track multiple days in a month or year. update this logic if exchange specifies rules for it
    }
    else if(m_intervalMS >= 1000*3600) // hour
    {
        int hourInterval = m_intervalMS/(1000*3600);
        QTime currentTime = currentDateTime.time();
        int startOfThisHourInterval = currentTime.hour()/hourInterval; // to remove decimal part
        startOfThisHourInterval *= hourInterval;
        targetDateTime = currentDateTime;
        targetDateTime.setTime(QTime(startOfThisHourInterval, 0, 0));
        targetDateTime = targetDateTime.addSecs(hourInterval*3600);
    }
    else if(m_intervalMS >= 1000*60) // minute
    {
        int minuteInterval = m_intervalMS/(1000*60);
        QTime currentTime = currentDateTime.time();
        int startOfThisMinuteInterval = currentTime.minute()/minuteInterval; // to remove decimal part
        startOfThisMinuteInterval *= minuteInterval;
        targetDateTime = currentDateTime;
        targetDateTime.setTime(QTime(currentTime.hour(), startOfThisMinuteInterval, 0));
        targetDateTime = targetDateTime.addSecs(minuteInterval*60);
    }
    else if(m_intervalMS >= 1000) // second
    {
        int secondInterval = m_intervalMS/(1000);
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
        targetDateTime = targetDateTime.addMSecs(m_intervalMS);
    }
    timer.setInterval(currentDateTime.msecsTo(targetDateTime));
    timer.start();
}

int DeterministicTimer::intervalMS() const
{
    return m_intervalMS;
}
