#ifndef DETERMINISTICTIMER_H
#define DETERMINISTICTIMER_H

#include <QObject>
#include <QTimer>
#include <QtGlobal>
#include <QDateTime>

class DeterministicTimer : public QObject
{
    Q_OBJECT
public:
    explicit DeterministicTimer(int interval, QObject *parent = nullptr);
    int msecsToReset() const;
    void setMSecsToReset(int msecs);

    int intervalMS() const;

signals:
    void timeout();

private slots:
    void setTimerToGoOffAtNextInterval();

private:
    QTimer timer;
    int m_intervalMS;
};

#endif // DETERMINISTICTIMER_H
